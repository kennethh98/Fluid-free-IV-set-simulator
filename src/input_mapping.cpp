#include "input_mapping.h"
#include "config.h"

static float clamp01(float x) {
  if (x < 0.0f) return 0.0f;
  if (x > 1.0f) return 1.0f;
  return x;
}

float mapTofRawToValvePosition(float rawTof) {
  // Map the raw TOF reading to a normalized valve position.
  // 0.0 corresponds to fully closed and 1.0 to fully open.
  float t = (DIST_CLOSED_MM - rawTof) / (DIST_CLOSED_MM - DIST_OPEN_MM);
  return clamp01(t);
}

float mapPotRawToValvePosition(float rawPot) {
  // Map the raw potentiometer reading to a normalized valve position.
  // This formulation works regardless of whether the raw values increase
  // or decrease from closed to open.
  float t = (rawPot - POT_CLOSED_RAW) / float(POT_OPEN_RAW - POT_CLOSED_RAW);
  return clamp01(t);
}