#include <Arduino.h>
#include "config.h"
#include "flow_mapping.h"
#include "input_mapping.h"
#include "drip_led.h"
#include "tof_sensor.h"
#include "pot_sensor.h"

// Normalized valve position in the range 0.0-1.0.
float rawValvePosition = 0.0f;
float filteredValvePosition = 0.0f;

// Flow values in drops per minute (gtt/min).
float targetGtt = 0.0f;
float smoothedGtt = 0.0f;

// Timing variables for serial output and LED updates.
unsigned long lastPrintMs = 0;
unsigned long lastLoopUs = 0;

// Keep track of whether the TOF sensor is available.
bool tofAvailable = false;

// Available input sources for controlling the valve position.
enum SensorInputMode {
  SENSOR_INPUT_TOF,
  SENSOR_INPUT_POT
};

SensorInputMode currentInputMode = SENSOR_INPUT_POT;

// Read serial commands from the GUI and switch the active input source.
void handleSerialCommands() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();

  if (cmd == "MODE:TOF") {
    if (tofAvailable) {
      currentInputMode = SENSOR_INPUT_TOF;
      Serial.println("ACK:MODE:TOF");
    } else {
      currentInputMode = SENSOR_INPUT_POT;
      Serial.println("NACK:MODE:TOF_UNAVAILABLE");
    }
  } 
  else if (cmd == "MODE:POT") {
    currentInputMode = SENSOR_INPUT_POT;
    Serial.println("ACK:MODE:POT");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("Starting IV flow simulation");

  dripLedSetup();
  potSetup();

  tofAvailable = tofSetup();

  if (tofAvailable) {
    currentInputMode = SENSOR_INPUT_TOF;
    Serial.println("TOF sensor available");
  } else {
    currentInputMode = SENSOR_INPUT_POT;
    Serial.println("TOF sensor unavailable, defaulting to potentiometer");
  }

  rawValvePosition = 0.0f;
  filteredValvePosition = 0.0f;
  targetGtt = mapValvePositionToGtt(filteredValvePosition);
  smoothedGtt = targetGtt;

  lastLoopUs = micros();

  Serial.println("Sensors ready");
  Serial.println("valve_pos,ml_min,raw_sensor,mode");
}

void loop() {
  unsigned long nowUs = micros();
  float dtSeconds = (nowUs - lastLoopUs) / 1000000.0f;
  lastLoopUs = nowUs;

  handleSerialCommands();

  float rawSensorValue = 0.0f;
  bool gotMeasurement = false;

  // Read the selected sensor and convert its raw output to a normalized valve position.
  if (currentInputMode == SENSOR_INPUT_TOF) {
    gotMeasurement = readTofRaw(rawSensorValue);

    if (gotMeasurement) {
      rawValvePosition = mapTofRawToValvePosition(rawSensorValue);
    } else {
      currentInputMode = SENSOR_INPUT_POT;
      Serial.println("INFO:FALLBACK_TO_POT");
    }
  }
  else if (currentInputMode == SENSOR_INPUT_POT) {
    gotMeasurement = readPotRaw(rawSensorValue);

    if (gotMeasurement) {
      rawValvePosition = mapPotRawToValvePosition(rawSensorValue);
    }
  }

  if (gotMeasurement) {
    // Smooth the valve position to reduce noise from the sensor input.
    filteredValvePosition =
        positionAlpha * rawValvePosition +
        (1.0f - positionAlpha) * filteredValvePosition;

    // Convert valve position to flow rate and smooth the result.
    targetGtt = mapValvePositionToGtt(filteredValvePosition);

    smoothedGtt =
        flowAlpha * targetGtt +
        (1.0f - flowAlpha) * smoothedGtt;

    // Treat very small flow values as zero to avoid flicker and unstable behavior.
    if (smoothedGtt < GTT_DEADBAND) {
      smoothedGtt = 0.0f;
    }
  }

  // Update the LED drip animation continuously based on the smoothed flow rate.
  updateDripLedContinuous(dtSeconds, smoothedGtt);

  // Send valve position and flow rate to the GUI at a fixed interval.
  unsigned long nowMs = millis();
  if (nowMs - lastPrintMs >= SERIAL_PRINT_INTERVAL_MS) {
    lastPrintMs = nowMs;

    float smoothedMlPerMin = gttToMlPerMin(smoothedGtt);

    Serial.print(filteredValvePosition, 3);
    Serial.print(",");
    Serial.print(smoothedMlPerMin, 2);
    Serial.print(",");
    Serial.print(rawSensorValue, 2);
    Serial.print(",");
    Serial.println(currentInputMode == SENSOR_INPUT_TOF ? "TOF" : "POT");
  }
}