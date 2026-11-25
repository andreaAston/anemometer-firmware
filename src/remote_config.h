#pragma once
#include <Arduino.h>

// Fetches the latest wind_cal_factor from the Supabase `device_config`
// table. Call only when wifi_is_connected() is true — this makes one
// GET request and returns immediately if it fails, falling back to
// the value already in memory (initially WIND_CAL_FACTOR from config.h).
//
// Returns true if a new value was fetched and applied, false otherwise
// (network failure, parse failure, or value unchanged).
bool remote_config_sync(float& cal_factor_inout);
