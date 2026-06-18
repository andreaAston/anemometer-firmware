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
 *    6. Enter deep sleep for duration determined by power state
 */

#include <Arduino.h>
#include "config.h"
#include "power_manager.h"
#include "wind_sensor.h"
#include "rtc_module.h"
#include "sd_logger.h"
#include "wifi_uploader.h"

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

    // ── 6. WiFi Upload (only when power allows) ───────────────────────────────
    if (pwr.wifi_allowed) {
        if (wifi_connect()) {
            wifi_upload_entry(entry);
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
