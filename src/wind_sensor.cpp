#include "wind_sensor.h"

// volatile: modified inside ISR, must not be cached by compiler
volatile uint32_t _pulse_count = 0;

// Runtime calibration factor — defaults to config.h's WIND_CAL_FACTOR but
// can be overwritten by remote_config_sync() after fetching from Supabase.
//
// Stored in RTC memory (RTC_DATA_ATTR), which survives deep sleep — unlike
// normal RAM, which resets on every wake since deep sleep is a full reboot.
// This means a value synced during a WiFi-on cycle carries forward through
// any number of subsequent WiFi-off cycles (MODERATE/LOW/CRITICAL power),
// instead of silently falling back to the config.h default the moment WiFi
// drops — exactly the situation where calibration accuracy matters most.
RTC_DATA_ATTR static float _cal_factor = WIND_CAL_FACTOR;

// IRAM_ATTR: keeps ISR in fast RAM — required for reliable interrupt response
void IRAM_ATTR hall_isr() {
    _pulse_count++;
}

void wind_init() {
    pinMode(PIN_HALL_SENSOR, INPUT_PULLUP);
    // A3144 output goes LOW when magnet passes → trigger on FALLING edge
    attachInterrupt(digitalPinToInterrupt(PIN_HALL_SENSOR), hall_isr, FALLING);
}

void wind_set_cal_factor(float factor) {
    _cal_factor = factor;
}

float wind_get_cal_factor() {
    return _cal_factor;
}

WindReading wind_measure() {
    _pulse_count = 0;
    uint32_t start = millis();

    delay(WIND_PULSE_WINDOW_MS);   // Count pulses for the defined window

    uint32_t elapsed = millis() - start;
    uint32_t pulses  = _pulse_count;   // Snapshot after window closes

    WindReading r;
    r.pulse_count = pulses;
    r.window_ms   = elapsed;

    // 1 magnet per revolution → pulses = revolutions over window
    float rps    = pulses / (elapsed / 1000.0f);   // revolutions per second
    float rpm    = rps * 60.0f;
    r.speed_kmh  = rpm * _cal_factor;               // runtime calibration factor applied
    r.speed_ms   = r.speed_kmh / 3.6f;

    return r;
}
