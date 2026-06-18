#pragma once
#include <Arduino.h>
#include <RTClib.h>

bool    rtc_init();
String  rtc_get_timestamp();    // Returns "YYYY-MM-DD HH:MM:SS"
bool    rtc_is_running();
float   rtc_get_temperature();  // DS3231 has onboard temp sensor — free bonus data
