#include "MyClass.h"
#include <Arduino.h>  // Required for Serial in .cpp files

void MyClass::sayHello() {
    Serial.println("Hello from MyClass!");
}
