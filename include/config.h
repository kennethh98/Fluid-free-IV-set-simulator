#pragma once

// -----------------------------------------------------------------------------
// Hardware configuration
// -----------------------------------------------------------------------------

static const int LED_PIN_TOP = 27;
static const int LED_PIN_MID = 33;
static const int LED_PIN_BOTTOM = 15;

static const int POT_PIN = 32;

// ESP32 PWM configuration for the three LEDs.
static const int LED_PWM_CHANNEL_TOP = 0;
static const int LED_PWM_CHANNEL_MID = 1;
static const int LED_PWM_CHANNEL_BOTTOM = 2;

static const int LED_PWM_FREQ = 5000;
static const int LED_PWM_RESOLUTION = 8;  // 8-bit PWM: 0-255

// -----------------------------------------------------------------------------
// Sensor calibration
// -----------------------------------------------------------------------------

// Raw TOF readings for the fully open and fully closed valve positions.
static const float DIST_OPEN_MM = 38.0f;
static const float DIST_CLOSED_MM = 58.0f;

// Raw potentiometer readings for the fully closed and fully open valve positions.
static const int POT_CLOSED_RAW = 3500;
static const int POT_OPEN_RAW = 100;

// Drop factor for the physical IV set used during calibration.
static const float DROP_FACTOR_GTT_PER_ML = 20.0f;

// -----------------------------------------------------------------------------
// LED animation configuration
// -----------------------------------------------------------------------------

// Fraction of the build cycle used for forming the droplet in the top LED.
static const float RAMP_FRACTION = 0.90f;

// Maximum brightness of the top LED during droplet formation.
static const int TOP_LED_MAX_BRIGHTNESS = 100;

// Brightness of the falling droplet LEDs.
static const int FALL_LED_MID_BRIGHTNESS = 5;
static const int FALL_LED_BOTTOM_BRIGHTNESS = 5;

// Duration of each stage in the falling droplet animation.
static const float FALL_MID_DURATION_S = 0.07f;
static const float FALL_BOTTOM_DURATION_S = 0.07f;

// -----------------------------------------------------------------------------
// Filtering and runtime behavior
// -----------------------------------------------------------------------------

// Smoothing factor for the normalized valve position.
static const float positionAlpha = 0.15f;

// Smoothing factor for the flow output in gtt/min.
static const float flowAlpha = 0.12f;

// Flow values below this threshold are treated as zero.
static const float GTT_DEADBAND = 1.0f;

// Serial output interval used by the desktop GUI.
static const unsigned long SERIAL_PRINT_INTERVAL_MS = 100;

// -----------------------------------------------------------------------------
// Flow model configuration
// -----------------------------------------------------------------------------

// The physical valve calibration curve was measured over a 30 mm travel range.
static const float VALVE_TRAVEL_MAX_MM = 30.0f;