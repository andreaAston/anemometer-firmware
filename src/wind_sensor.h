#pragma once
#include <Arduino.h>
#include "config.h"

struct WindReading {
    float    speed_ms;      // Wind speed in metres per second
    float    speed_kmh;     // Wind speed in km/h
    uint32_t pulse_count;   // Raw pulse count over measurement window
    uint32_t window_ms;     // Actual window duration in ms
};

void        wind_init();
WindReading wind_measure();  // Blocking for WIND_PULSE_WINDOW_MS milliseconds

// Calibration factor is runtime-adjustable (default from config.h's
// WIND_CAL_FACTOR) so remote_config_sync() can update it without
// requiring a re-flash. wind_get_cal_factor() is passed by reference
// into remote_config_sync() each wake cycle.
void  wind_set_cal_factor(float factor);
float wind_get_cal_factor();
