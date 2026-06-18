#pragma once
#include <Arduino.h>
#include "config.h"
#include "power_manager.h"

// Shared struct — used by both SD logger and WiFi uploader
struct LogEntry {
    String     timestamp;
    float      wind_speed_ms;
    float      wind_speed_kmh;
    float      voltage;
    float      energy_joules;
    bool       ldo_ok;
    PowerState pwr_state;
};

bool sd_init();
bool sd_write_entry(const LogEntry& entry);
bool sd_ensure_header();
long sd_get_entry_count();   // Returns number of data rows (excluding header)
