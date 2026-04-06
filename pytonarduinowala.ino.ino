#include <LiquidCrystal.h>
#include <Arduino.h>

// LCD
LiquidCrystal lcd(23, 25, 27, 29, 31, 33);

// Faces U, D, L, R, F, B(N)
static const char    FACES[]     = {'U','D','L','R','F','B'};
static const uint8_t STEP_PIN[] = { 54, 36, 26, 46, 60, 41 };
static const uint8_t DIR_PIN[]  = { 55, 34, 28, 48, 61, 35 };
static const uint8_t EN_PIN[]   = { 38, 30, 24, 62, 56, 43 };
// SLEEP for the B‐driver
#define SLP_N 44

static const uint16_t STEPS_PER_Q = 50;
static const uint32_t STEP_US     = 1000;

// hand‐computed port registers & bitmasks
volatile uint8_t *stepPort[6], *dirPort[6], *enPort[6];
uint8_t          stepMask[6],   dirMask[6],   enMask[6];
volatile uint8_t *sleepPort;
uint8_t           sleepMask;

// custom “wink” char
byte wink[8] = {
  B00000,B01010,B00000,B00000,
  B10001,B00010,B00100,B00000
};

#define SET_HIGH(p,m) (*(p)|= (m))
#define SET_LOW( p,m) (*(p)&=~(m))

// --- Move structure ---
struct Move {
  char f;
  int t;
  bool cw;
};
Move moves[64];
uint8_t moveCount = 0;
uint8_t moveIndex = 0;
bool solving = false;
unsigned long t0 = 0;
float solveTime = 0.0;
bool showResult = false;
uint8_t resultPhase = 0;
unsigned long resultTimestamp = 0;

String inputLine;

int8_t faceIndex(char f){
  for(int8_t i=0;i<6;i++) if(FACES[i]==f) return i;
  return -1;
}

void moveMotor(char f,int turns,bool cw){
  int8_t i=faceIndex(f); if(i<0) return;
  // wake + enable
  if(i==5) SET_HIGH(sleepPort, sleepMask);
  SET_LOW(enPort[i], enMask[i]);
  // dir
  if(cw) SET_HIGH(dirPort[i], dirMask[i]);
  else   SET_LOW (dirPort[i], dirMask[i]);
  delayMicroseconds(5);
  // step
  int steps = turns*STEPS_PER_Q;
  for(int j=0;j<steps;j++){
    SET_HIGH(stepPort[i], stepMask[i]);
    delayMicroseconds(STEP_US);
    SET_LOW (stepPort[i], stepMask[i]);
    delayMicroseconds(STEP_US);
  }
  // disable + sleep
  SET_HIGH(enPort[i], enMask[i]);
  if(i==5) SET_LOW(sleepPort, sleepMask);
}

void moveTwo(char f1,int t1,bool c1,char f2,int t2,bool c2){
  int8_t i1=faceIndex(f1), i2=faceIndex(f2);
  if(i1<0||i2<0) return;
  if(i1==5||i2==5) SET_HIGH(sleepPort,sleepMask);
  SET_LOW(enPort[i1],enMask[i1]);
  SET_LOW(enPort[i2],enMask[i2]);
  // dirs
  if(c1) SET_HIGH(dirPort[i1], dirMask[i1]); else SET_LOW(dirPort[i1],dirMask[i1]);
  if(c2) SET_HIGH(dirPort[i2], dirMask[i2]); else SET_LOW(dirPort[i2],dirMask[i2]);
  delayMicroseconds(5);
  int mx = max(t1,t2);
  for(int s=0;s<mx*STEPS_PER_Q;s++){
    if(s<t1*STEPS_PER_Q) SET_HIGH(stepPort[i1],stepMask[i1]);
    if(s<t2*STEPS_PER_Q) SET_HIGH(stepPort[i2],stepMask[i2]);
    delayMicroseconds(STEP_US);
    if(s<t1*STEPS_PER_Q) SET_LOW (stepPort[i1],stepMask[i1]);
    if(s<t2*STEPS_PER_Q) SET_LOW (stepPort[i2],stepMask[i2]);
    delayMicroseconds(STEP_US);
  }
  SET_HIGH(enPort[i1],enMask[i1]);
  SET_HIGH(enPort[i2],enMask[i2]);
  if(i1==5||i2==5) SET_LOW(sleepPort,sleepMask);
}

// --- Parse moves into the moves[] array ---
void parseMoves(const String &seq){
  moveCount = 0;
  for(uint16_t i=0;i<seq.length();i++){
    char c=seq[i]; if(c==' ') continue;
    int turns=1; bool cw=true;
    if(i+1<seq.length()){
      if(seq[i+1]=='2'){turns=2; i++;}
      else if(seq[i+1]=='\''){cw=false; i++;}
    }
    moves[moveCount++] = {c,turns,cw};
  }
  moveIndex = 0;
}

// --- LCD Timer Helper ---
void updateTimerDisplay(float t) {
  char buffer[8];
  dtostrf(t, 5, 2, buffer);
  lcd.setCursor(0,1);
  lcd.print("Time: ");
  lcd.print(buffer);
  lcd.print("s ");
}

// --- Setup ---
void setup(){
  Serial.begin(115200);
  lcd.begin(16,2);
  lcd.createChar(0,wink);
  // pin inits + port lookups
  for(uint8_t i=0;i<6;i++){
    pinMode(EN_PIN[i],OUTPUT);
    digitalWrite(EN_PIN[i],HIGH);
    enPort[i] = portOutputRegister(digitalPinToPort(EN_PIN[i]));
    enMask[i] = digitalPinToBitMask(EN_PIN[i]);

    pinMode(STEP_PIN[i],OUTPUT);
    digitalWrite(STEP_PIN[i],LOW);
    stepPort[i] = portOutputRegister(digitalPinToPort(STEP_PIN[i]));
    stepMask[i] = digitalPinToBitMask(STEP_PIN[i]);

    pinMode(DIR_PIN[i],OUTPUT);
    digitalWrite(DIR_PIN[i],LOW);
    dirPort[i] = portOutputRegister(digitalPinToPort(DIR_PIN[i]));
    dirMask[i] = digitalPinToBitMask(DIR_PIN[i]);
  }
  pinMode(SLP_N,OUTPUT);
  digitalWrite(SLP_N,LOW);
  sleepPort = portOutputRegister(digitalPinToPort(SLP_N));
  sleepMask = digitalPinToBitMask(SLP_N);

  lcd.clear();
  lcd.setCursor(0,0); lcd.print("Waiting commands");
  Serial.println("READY");
}

// --- Main Loop ---
void loop(){
  // If currently solving, process one move per loop
  if (solving) {
    if (moveIndex < moveCount) {
      // Show solving message and update timer
      lcd.setCursor(0,0);
      lcd.print("Solving...        ");
      float t = (millis() - t0) / 1000.0;
      updateTimerDisplay(t);

      // Process current move
      char f1 = moves[moveIndex].f;
      int t1 = moves[moveIndex].t;
      bool c1 = moves[moveIndex].cw;

      // Only pair with the NEXT move if it is an opposite face
      if (moveIndex + 1 < moveCount) {
        char f2 = moves[moveIndex + 1].f;
        bool isOpposite = (f1=='U'&&f2=='D')||(f1=='D'&&f2=='U')||
                          (f1=='L'&&f2=='R')||(f1=='R'&&f2=='L')||
                          (f1=='F'&&f2=='B')||(f1=='B'&&f2=='F');
        if (isOpposite) {
          int t2 = moves[moveIndex + 1].t;
          bool c2 = moves[moveIndex + 1].cw;
          moveTwo(f1, t1, c1, f2, t2, c2);
          moveIndex += 2; // Skip both moves
          return;
        }
      }
      // Otherwise, just do the single move
      moveMotor(f1, t1, c1);
      moveIndex++;
    } else {
      // Finished all moves
      solving = false;
      solveTime = (millis() - t0) / 1000.0;
      showResult = true;
      resultPhase = 0;
      resultTimestamp = millis();
      Serial.print("TIME: ");
      Serial.println(solveTime,3);
    }
    return;
  }

  // Show result sequence after solving
  if (showResult) {
    char buffer[8];
    dtostrf(solveTime, 5, 2, buffer);
    unsigned long now = millis();

    switch (resultPhase) {
      case 0: // Show "Time: X.XXs" 4 times
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Time: ");
        lcd.print(buffer);
        lcd.print("s");
        resultPhase = 1;
        resultTimestamp = now;
        break;
      case 1:
        if (now - resultTimestamp > 2000) {
          static uint8_t repeat = 1;
          if (repeat < 4) {
            lcd.clear();
            delay(200);
            lcd.setCursor(0, 0);
            lcd.print("Time: ");
            lcd.print(buffer);
            lcd.print("s");
            resultTimestamp = millis();
            repeat++;
          } else {
            repeat = 1;
            resultPhase = 2;
            resultTimestamp = millis();
          }
        }
        break;
      case 2: // Final solved message
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Your cube was");
        lcd.setCursor(0, 1);
        lcd.print("solved in ");
        lcd.print(buffer);
        lcd.print("s");
        resultPhase = 3;
        resultTimestamp = now;
        break;
      case 3:
        if (now - resultTimestamp > 2000) {
          lcd.clear();
          lcd.setCursor(0,0); lcd.print("Waiting commands");
          showResult = false;
        }
        break;
    }
    return;
  }

  // Read serial input and start solving if a command is received
  while(Serial.available()){
    char c = Serial.read();
    if(c=='\n'){
      inputLine.trim();
      if(inputLine.length()){
        // Show "The cube is going to be solved..." for 2 seconds
        lcd.clear();
        lcd.setCursor(0,0);
        lcd.print("Cube is going");
        lcd.setCursor(0,1);
        lcd.print("to be solved...");
        delay(2000);
        // Prepare to solve
        parseMoves(inputLine);
        moveIndex = 0;
        solving = true;
        t0 = millis();

        // Show initial solving screen
        lcd.clear();
        lcd.setCursor(0,0);
        lcd.print("Solving...");
        lcd.setCursor(0,1);
        lcd.print("Time: 0.00s");
        Serial.println("START");
      }
      inputLine = "";
    } else {
      inputLine += c;
    }
  }
}
