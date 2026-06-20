/**
 * ═══════════════════════════════════════════════════════════════════════
 *  MUBAS Self-Powered Energy-Aware Data Logging Anemometer
 *  Andrea Aston (BECE/21/SS/002) & Stefano Chikalipo (BEEE/21/SS/002)
 *  Electronics and Computer Engineering | MUBAS | FYP 2026
 * ═══════════════════════════════════════════════════════════════════════
 *
 *  Wake cycle (everything runs in setup() — loop() is intentionally empty):
 *    1. Read supercap voltage → determine power state
 *    2. Measure wind speed via Hall effect pulse counting (3s window)
 *    3. Get RTC timestamp from DS3231
 *    4. Log entry to SD card (always — regardless of power state)
 *    5. Upload to Supabase via WiFi (only when power state allows)
 *    6. Sync wind_cal_factor from Supabase device_config (same WiFi window)
 *    7. Enter deep sleep for duration determined by power state
 *
 *  NOTE on calibration persistence: wind_sensor's _cal_factor lives in RTC
 *  memory, which survives deep sleep (unlike normal RAM). So once a value
 *  is synced from Supabase during a WiFi-on cycle, it carries forward
 *  through any number of WiFi-off cycles (MODERATE/LOW/CRITICAL power)
 *  instead of resetting to config.h's default. Only a full power-cycle
 *  (cold boot, not deep-sleep wake) resets it to the config.h default.
 */

#include <Arduino.h>
#include "config.h"
#include "power_manager.h"
#include "wind_sensor.h"
#include "rtc_module.h"
#include "sd_logger.h"
#include "wifi_uploader.h"
#include "remote_config.h"

void setup() {
    Serial.begin(SERIAL_BAUD);
    delay(100);
    Serial.println("\n╔════════════════════════════════════╗");
    Serial.println("║   MUBAS ANEMOMETER — WAKE CYCLE    ║");
    Serial.println("╚════════════════════════════════════╝");

    // ── 1. Power State ────────────────────────────────────────────────────────
    PowerReading pwr = pm_read_power();
    Serial.printf("[PWR]  %.3fV | %s | %.1fJ | LDO:%s | WiFi:%s\n",
                  pwr.voltage,
                  pm_state_to_string(pwr.state).c_str(),
                  pwr.energy_joules,
                  pwr.ldo_healthy  ? "OK"  : "WARN",
                  pwr.wifi_allowed ? "ON"  : "OFF");

    // ── 2. Wind Speed ─────────────────────────────────────────────────────────
    wind_init();
    WindReading wind = wind_measure();
    Serial.printf("[WIND] %.3f m/s | %.2f km/h | %d pulses / %dms\n",
                  wind.speed_ms, wind.speed_kmh,
                  wind.pulse_count, wind.window_ms);

    // ── 3. Timestamp ──────────────────────────────────────────────────────────
    bool   rtc_ok = rtc_init();
    String ts     = rtc_get_timestamp();
    Serial.printf("[RTC]  %s | %.1f°C | %s\n",
                  ts.c_str(),
                  rtc_get_temperature(),
                  rtc_ok ? "OK" : "FALLBACK-TIME");

    // ── 4. Build Entry ────────────────────────────────────────────────────────
    LogEntry entry;
    entry.timestamp      = ts;
    entry.wind_speed_ms  = wind.speed_ms;
    entry.wind_speed_kmh = wind.speed_kmh;
    entry.voltage        = pwr.voltage;
    entry.energy_joules  = pwr.energy_joules;
    entry.ldo_ok         = pwr.ldo_healthy;
    entry.pwr_state      = pwr.state;

    // ── 5. SD Card (always attempt) ───────────────────────────────────────────
    if (sd_init()) {
        bool wrote = sd_write_entry(entry);
        Serial.printf("[SD]   %s | Total entries: %ld\n",
                      wrote ? "OK" : "WRITE FAILED",
                      sd_get_entry_count());
    } else {
        Serial.println("[SD]   INIT FAILED");
    }

    // ── 6. WiFi Upload + Remote Config Sync (only when power allows) ───────────
    // Order matters: upload first (this cycle's data is the priority), then
    // sync config (affects NEXT cycle's wind_measure(), not this one — the
    // measurement already happened in step 2, before WiFi was even up).
    if (pwr.wifi_allowed) {
        if (wifi_connect()) {
            wifi_upload_entry(entry);

            float cal = wind_get_cal_factor();
            if (remote_config_sync(cal)) {
                wind_set_cal_factor(cal);
                Serial.printf("[CFG]  Applied for next cycle: %.3f\n", cal);
            }

            wifi_disconnect();
        }
    } else {
        Serial.printf("[WIFI] Skipped — state is %s\n",
                      pm_state_to_string(pwr.state).c_str());
    }

    // ── 7. Deep Sleep ─────────────────────────────────────────────────────────
    Serial.println("─────────────────────────────────────");
    pm_enter_deep_sleep(pm_get_sleep_duration(pwr.state));
}

void loop() {
    // Intentionally empty.
    // The ESP32 never reaches loop() — it deep sleeps and reboots to setup().
}
