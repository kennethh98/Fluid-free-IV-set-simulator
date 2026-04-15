#include <Arduino.h>
#include "pot_sensor.h"
#include "config.h"

void potSetup() {
  pinMode(POT_PIN, INPUT);
}

bool readPotRaw(float &rawPot) {
  rawPot = (float)analogRead(POT_PIN);
  return true;
}