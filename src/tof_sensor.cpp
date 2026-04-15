#include <Arduino.h>
#include <Wire.h>
#include <VL53L0X.h>
#include "tof_sensor.h"

static VL53L0X sensor;
static bool tofInitialized = false;

bool tofSetup() {
  Wire.begin();

  if (!sensor.init()) {
    Serial.println("TOF sensor not detected");
    tofInitialized = false;
    return false;
  }

  sensor.setTimeout(500);
  sensor.startContinuous();
  tofInitialized = true;

  Serial.println("TOF sensor initialized");
  return true;
}

bool readTofRaw(float &rawTof) {
  if (!tofInitialized) {
    return false;
  }

  uint16_t reading = sensor.readRangeContinuousMillimeters();

  if (sensor.timeoutOccurred()) {
    return false;
  }

  rawTof = (float)reading;
  return true;
}