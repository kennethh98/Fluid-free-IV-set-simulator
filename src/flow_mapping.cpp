#include "flow_mapping.h"
#include "config.h"

namespace {
  const int NUM_FLOW_POINTS = 7;

  // Measured valve positions from the physical calibration,
  // normalized to the range 0.0-1.0.
  const float valvePositionTable[NUM_FLOW_POINTS] = {
    0.0f,
    5.0f / VALVE_TRAVEL_MAX_MM,
    10.0f / VALVE_TRAVEL_MAX_MM,
    15.0f / VALVE_TRAVEL_MAX_MM,
    20.0f / VALVE_TRAVEL_MAX_MM,
    25.0f / VALVE_TRAVEL_MAX_MM,
    30.0f / VALVE_TRAVEL_MAX_MM
  };

  // Measured flow rates converted to drops per minute.
  const float flowTableGttMin[NUM_FLOW_POINTS] = {
    0.0f, 42.0f, 96.0f, 174.0f, 306.0f, 462.0f, 696.0f
  };
}

float mapValvePositionToGtt(float valvePosition) {
  // Clamp outside the calibrated range.
  if (valvePosition <= valvePositionTable[0]) {
    return flowTableGttMin[0];
  }

  if (valvePosition >= valvePositionTable[NUM_FLOW_POINTS - 1]) {
    return flowTableGttMin[NUM_FLOW_POINTS - 1];
  }

  // Interpolate linearly between the nearest calibration points.
  for (int i = 0; i < NUM_FLOW_POINTS - 1; i++) {
    float x0 = valvePositionTable[i];
    float x1 = valvePositionTable[i + 1];
    float y0 = flowTableGttMin[i];
    float y1 = flowTableGttMin[i + 1];

    if (valvePosition >= x0 && valvePosition <= x1) {
      float t = (valvePosition - x0) / (x1 - x0);
      return y0 + t * (y1 - y0);
    }
  }

  return 0.0f;
}

float gttToMlPerMin(float gttPerMin) {
  return gttPerMin / DROP_FACTOR_GTT_PER_ML;
}