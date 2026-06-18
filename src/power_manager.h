#pragma once
#include <Arduino.h>
#include "config.h"

// Power states map directly to Table 5.3-4 in the project proposal
enum PowerState {
    PWR_FULL,       // >4.5V  — all systems go, WiFi allowed
    PWR_HIGH,       // 4.0-4.5V — WiFi still allowed
    PWR_MODERATE,   // 3.5-4.0V — WiFi off, SD log only
    PWR_LOW,        // 3.0-3.5V — SD log only, long sleep
    PWR_CRITICAL    // <3.0V  — emergency sleep, recover energy
};

struct PowerReading {
    float      voltage;         // Actual supercap voltage (V)
    float      energy_joules;   // Usable energy remaining (J)
    PowerState state;
    bool       ldo_healthy;     // False if below AMS1117 dropout threshold
    bool       wifi_allowed;    // True only at PWR_FULL and PWR_HIGH
};

PowerReading  pm_read_power();
uint64_t      pm_get_sleep_duration(PowerState state);
void          pm_enter_deep_sleep(uint64_t duration_us);
String        pm_state_to_string(PowerState state);
float         pm_read_voltage_raw();   // Exposed for isolated testing
