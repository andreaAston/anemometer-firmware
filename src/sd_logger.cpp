#include "sd_logger.h"
#include <SD.h>
#include <FS.h>
#include <SPI.h>

static bool _sd_ready = false;

bool sd_init() {
    if (!SD.begin(PIN_SD_CS)) {
        Serial.println("SD ERROR: Card mount failed — check wiring and FAT32 format");
        _sd_ready = false;
        return false;
    }
    _sd_ready = true;
    return sd_ensure_header();
}

bool sd_ensure_header() {
    if (!_sd_ready) return false;
    if (!SD.exists(SD_LOG_FILENAME)) {
        File f = SD.open(SD_LOG_FILENAME, FILE_WRITE);
        if (!f) {
            Serial.println("SD ERROR: Cannot create log file");
            return false;
        }
        f.println(CSV_HEADER);
        f.close();   // Close immediately
        Serial.println("SD: Created new log file with header");
    }
    return true;
}

bool sd_write_entry(const LogEntry& entry) {
    if (!_sd_ready) return false;

    // Open → write ONE line → close immediately on every call
    // This is the primary defence against SD corruption on power loss
    File f = SD.open(SD_LOG_FILENAME, FILE_APPEND);
    if (!f) {
        Serial.println("SD ERROR: Cannot open file for append");
        return false;
    }

    f.printf("%s,%.3f,%.2f,%.3f,%.2f,%d,%s\n",
             entry.timestamp.c_str(),
             entry.wind_speed_ms,
             entry.wind_speed_kmh,
             entry.voltage,
             entry.energy_joules,
             entry.ldo_ok ? 1 : 0,
             "PLACEHOLDER_STATE");  // pm_state_to_string lives in power_manager

    f.close();
    return true;
}

long sd_get_entry_count() {
    if (!_sd_ready || !SD.exists(SD_LOG_FILENAME)) return -1;
    File f = SD.open(SD_LOG_FILENAME, FILE_READ);
    if (!f) return -1;
    long lines = 0;
    while (f.available()) {
        if (f.read() == '\n') lines++;
    }
    f.close();
    return max(0L, lines - 1);  // Subtract the header row
}
