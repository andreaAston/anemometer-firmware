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
