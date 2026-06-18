/**
 * TEST 3: sd_logger isolation test
 * ──────────────────────────────────
 * REQUIREMENTS:
 *   - MicroSD card formatted as FAT32 inserted
 *   - SD module wired: CS→GPIO5, MOSI→GPIO23, MISO→GPIO19, SCK→GPIO18
 *
 * WHAT IT DOES:
 *   - Writes 5 dummy log entries
 *   - Reports entry count
 *   - Remove SD card, insert into PC, open windlog.csv in Excel/text editor
 *
 * EXPECTED CSV OUTPUT:
 *   timestamp,wind_speed_ms,wind_speed_kmh,voltage_v,energy_j,ldo_ok,pwr_state
 *   2026-06-18 10:01:00,1.500,5.40,4.100,21.0,1,PLACEHOLDER_STATE
 *   2026-06-18 10:02:00,3.000,10.80,4.200,22.0,1,PLACEHOLDER_STATE
 *   ... (5 rows total)
 */

#include <Arduino.h>
#include "sd_logger.h"
#include "power_manager.h"

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("=== SD LOGGER ISOLATION TEST ===");

    if (!sd_init()) {
        Serial.println("FATAL: SD init failed — check wiring and FAT32 format");
        Serial.println("Halting.");
        while (true) delay(1000);
    }

    Serial.println("SD init OK — writing 5 test entries...");

    for (int i = 1; i <= 5; i++) {
        LogEntry e;
        e.timestamp      = "2026-06-18 10:0" + String(i) + ":00";
        e.wind_speed_ms  = 1.5f * i;
        e.wind_speed_kmh = e.wind_speed_ms * 3.6f;
        e.voltage        = 4.0f + (i * 0.1f);
        e.energy_joules  = 20.0f + i;
        e.ldo_ok         = (i <= 3);   // First 3 entries LDO OK, last 2 WARN
        e.pwr_state      = PWR_HIGH;

        bool ok = sd_write_entry(e);
        Serial.printf("  Entry %d: %s | V=%.1fV | Wind=%.1fm/s\n",
                      i, ok ? "OK" : "FAILED",
                      e.voltage, e.wind_speed_ms);
    }

    long count = sd_get_entry_count();
    Serial.printf("\nTotal entries in file: %ld\n", count);
    Serial.println("Remove SD card → verify windlog.csv on PC");
    Serial.println("Expected: 5 data rows + 1 header row");
}

void loop() {}
