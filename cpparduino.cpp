// C++ version for PlatformIO or avr-gcc (no Arduino IDE)
// Rubik's Cube solver motor controller

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>
#include <string.h>

// Define step/dir/en pins for each face
#define NUM_FACES 6
const char FACES[NUM_FACES] = {'U','D','L','R','F','B'};
const uint8_t STEP_PIN[NUM_FACES] = { PF0, PC1, PA4, PL3, PF6, PL6 }; // Arduino Mega pins
const uint8_t DIR_PIN[NUM_FACES]  = { PF1, PC3, PA6, PL5, PF7, PC2 };
const uint8_t EN_PIN[NUM_FACES]   = { PD7, PC7, PA2, PL4, PK2, PJ6 };
#define SLP_N PJ5 // SLEEP pin for B face (N-driver)

// Movement constants
#define STEPS_PER_QUARTER 50
#define STEP_DELAY_US     700

// Helper to set pin direction
void setOutput(uint8_t pin) {
    if (pin < 8) DDRD |= (1 << pin);
    else if (pin < 16) DDRC |= (1 << (pin - 8));
    else if (pin < 24) DDRB |= (1 << (pin - 16));
    else if (pin < 32) DDRA |= (1 << (pin - 24));
    else if (pin < 40) DDRL |= (1 << (pin - 32));
    else if (pin < 48) DDRF |= (1 << (pin - 40));
    else if (pin < 56) DDRK |= (1 << (pin - 48));
    else if (pin < 64) DDRJ |= (1 << (pin - 56));
}

void digitalHigh(uint8_t pin) {
    if (pin < 8) PORTD |= (1 << pin);
    else if (pin < 16) PORTC |= (1 << (pin - 8));
    else if (pin < 24) PORTB |= (1 << (pin - 16));
    else if (pin < 32) PORTA |= (1 << (pin - 24));
    else if (pin < 40) PORTL |= (1 << (pin - 32));
    else if (pin < 48) PORTF |= (1 << (pin - 40));
    else if (pin < 56) PORTK |= (1 << (pin - 48));
    else if (pin < 64) PORTJ |= (1 << (pin - 56));
}

void digitalLow(uint8_t pin) {
    if (pin < 8) PORTD &= ~(1 << pin);
    else if (pin < 16) PORTC &= ~(1 << (pin - 8));
    else if (pin < 24) PORTB &= ~(1 << (pin - 16));
    else if (pin < 32) PORTA &= ~(1 << (pin - 24));
    else if (pin < 40) PORTL &= ~(1 << (pin - 32));
    else if (pin < 48) PORTF &= ~(1 << (pin - 40));
    else if (pin < 56) PORTK &= ~(1 << (pin - 48));
    else if (pin < 64) PORTJ &= ~(1 << (pin - 56));
}

int8_t faceIndex(char f) {
    for (uint8_t i = 0; i < NUM_FACES; i++) if (FACES[i] == f) return i;
    return -1;
}

void moveMotor(char face, int turns, bool cw) {
    int8_t idx = faceIndex(face);
    if (idx < 0) return;

    if (idx == 5) digitalHigh(SLP_N);
    digitalLow(EN_PIN[idx]);
    if (cw) digitalHigh(DIR_PIN[idx]);
    else    digitalLow(DIR_PIN[idx]);

    int steps = turns * STEPS_PER_QUARTER;
    for (int i = 0; i < steps; i++) {
        digitalHigh(STEP_PIN[idx]);
        _delay_us(STEP_DELAY_US);
        digitalLow(STEP_PIN[idx]);
        _delay_us(STEP_DELAY_US);
    }

    digitalHigh(EN_PIN[idx]);
    if (idx == 5) digitalLow(SLP_N);
}

void executeMoves(const char *sequence) {
    char f;
    int turns;
    bool cw;
    while (*sequence) {
        if (*sequence == ' ') { sequence++; continue; }
        f = *sequence++;
        turns = 1;
        cw = true;
        if (*sequence == '2') { turns = 2; sequence++; }
        else if (*sequence == '\'') { cw = false; sequence++; }
        moveMotor(f, turns, cw);
    }
}

int main() {
    // Init all pins
    for (int i = 0; i < NUM_FACES; i++) {
        setOutput(STEP_PIN[i]); digitalLow(STEP_PIN[i]);
        setOutput(DIR_PIN[i]);  digitalLow(DIR_PIN[i]);
        setOutput(EN_PIN[i]);  digitalHigh(EN_PIN[i]); // disabled initially
    }
    setOutput(SLP_N); digitalLow(SLP_N);

    // Example sequence (you can replace this)
    const char *moveSequence = "L' F2 L' D L2 F' D' B2 L2 F U2 R2 U' F2 D F2 L2 U2 F2 U2";

    // Execute
    executeMoves(moveSequence);

    while (1); // Done
    return 0;
}
