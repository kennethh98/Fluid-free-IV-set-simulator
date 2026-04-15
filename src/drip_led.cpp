#include <Arduino.h>
#include "drip_led.h"
#include "config.h"

// Build phase for the next droplet in the range 0.0-1.0.
static float buildPhase = 0.0f;

// State for the falling droplet animation.
static bool fallActive = false;
static float fallTimer = 0.0f;

// Optional counter for debugging or future extensions.
static unsigned long emittedDrops = 0;

static void setTopLedBrightness(int value) {
  value = constrain(value, 0, 255);
  ledcWrite(LED_PWM_CHANNEL_TOP, value);
}

static void setMidLedBrightness(int value) {
  value = constrain(value, 0, 255);
  ledcWrite(LED_PWM_CHANNEL_MID, value);
}

static void setBottomLedBrightness(int value) {
  value = constrain(value, 0, 255);
  ledcWrite(LED_PWM_CHANNEL_BOTTOM, value);
}

void dripLedSetup() {
  ledcSetup(LED_PWM_CHANNEL_TOP, LED_PWM_FREQ, LED_PWM_RESOLUTION);
  ledcAttachPin(LED_PIN_TOP, LED_PWM_CHANNEL_TOP);

  ledcSetup(LED_PWM_CHANNEL_MID, LED_PWM_FREQ, LED_PWM_RESOLUTION);
  ledcAttachPin(LED_PIN_MID, LED_PWM_CHANNEL_MID);

  ledcSetup(LED_PWM_CHANNEL_BOTTOM, LED_PWM_FREQ, LED_PWM_RESOLUTION);
  ledcAttachPin(LED_PIN_BOTTOM, LED_PWM_CHANNEL_BOTTOM);

  setTopLedBrightness(0);
  setMidLedBrightness(0);
  setBottomLedBrightness(0);
}

void updateDripLedContinuous(float dtSeconds, float smoothedGtt) {
  // Turn off all LEDs and reset the animation when the flow is effectively zero.
  if (smoothedGtt < GTT_DEADBAND) {
    setTopLedBrightness(0);
    setMidLedBrightness(0);
    setBottomLedBrightness(0);

    buildPhase = 0.0f;
    fallActive = false;
    fallTimer = 0.0f;
    emittedDrops = 0;
    return;
  }

  // Convert flow from drops per minute to drops per second.
  float dropsPerSecond = smoothedGtt / 60.0f;

  // Advance the build phase continuously so the next droplet can form
  // even while the previous droplet is still falling.
  buildPhase += dropsPerSecond * dtSeconds;

  // Every whole number passed in buildPhase corresponds to one emitted droplet.
  unsigned long wholeDrops = (unsigned long)buildPhase;
  if (wholeDrops > 0) {
    buildPhase -= wholeDrops;
    emittedDrops += wholeDrops;

    // Restart the falling animation whenever a new droplet is emitted.
    fallActive = true;
    fallTimer = 0.0f;
  }

  // The top LED represents the droplet growing before release.
  int topBrightness = 0;
  if (buildPhase < RAMP_FRACTION) {
    float rampLocal = buildPhase / RAMP_FRACTION;
    topBrightness = (int)(rampLocal * TOP_LED_MAX_BRIGHTNESS);
  } else {
    // Hold the droplet near full brightness just before release.
    topBrightness = TOP_LED_MAX_BRIGHTNESS;
  }

  setTopLedBrightness(topBrightness);

  // Play the falling droplet animation on the lower LEDs.
  if (fallActive) {
    fallTimer += dtSeconds;

    if (fallTimer < FALL_MID_DURATION_S) {
      setMidLedBrightness(FALL_LED_MID_BRIGHTNESS);
      setBottomLedBrightness(0);
    } else if (fallTimer < (FALL_MID_DURATION_S + FALL_BOTTOM_DURATION_S)) {
      setMidLedBrightness(0);
      setBottomLedBrightness(FALL_LED_BOTTOM_BRIGHTNESS);
    } else {
      setMidLedBrightness(0);
      setBottomLedBrightness(0);
      fallActive = false;
      fallTimer = 0.0f;
    }
  } else {
    setMidLedBrightness(0);
    setBottomLedBrightness(0);
  }
}