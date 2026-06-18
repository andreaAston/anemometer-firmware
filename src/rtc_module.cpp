#include "rtc_module.h"

static RTC_DS3231 _rtc;
static bool       _rtc_ready = false;

bool rtc_init() {
    if (!_rtc.begin()) {
        Serial.println("RTC ERROR: DS3231 not found — check SDA/SCL wiring");
        _rtc_ready = false;
        return false;
    }
    if (_rtc.lostPower()) {
        // RTC lost its time (battery flat or first run)
        // Set to compile time as fallback — not accurate but better than epoch 0
        Serial.println("RTC WARNING: Lost power — setting to compile time");
        _rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    }
    _rtc_ready = true;
    return true;
}

String rtc_get_timestamp() {
    if (!_rtc_ready) return "1970-01-01 00:00:00";
    DateTime now = _rtc.now();
    char buf[20];
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d",
             now.year(), now.month(), now.day(),
             now.hour(), now.minute(), now.second());
    return String(buf);
}

bool rtc_is_running() {
    return _rtc_ready && !_rtc.lostPower();
}

float rtc_get_temperature() {
    if (!_rtc_ready) return -999.0f;
    return _rtc.getTemperature();
}
