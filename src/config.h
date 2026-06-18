#pragma once

// ═══════════════════════════════════════════════════════════════════════
//  MUBAS Self-Powered Anemometer — Central Configuration
//  Andrea Aston (BECE/21/SS/002) & Stefano Chikalipo (BEEE/21/SS/002)
//  All constants live HERE. Never hardcode values in other files.
// ═══════════════════════════════════════════════════════════════════════

// ── Pin Definitions ──────────────────────────────────────────────────────────
#define PIN_HALL_SENSOR       4     // A3144 Hall effect sensor output
#define PIN_VOLTAGE_DIVIDER   34    // ADC — supercap voltage divider (input-only pin)
#define PIN_SD_CS             5     // SD card SPI chip select
#define PIN_SDA               21    // I2C SDA for DS3231 RTC
#define PIN_SCL               22    // I2C SCL for DS3231 RTC
// SPI defaults used by SD lib: MOSI=23, MISO=19, SCK=18

// ── Voltage Thresholds (actual supercap voltage in V) ────────────────────────
// Divider is 100k/100k so ADC sees exactly half the supercap voltage
// These values are the ACTUAL supercap voltages after back-calculation
#define VOLT_FULL             4.5f  // >4.5V  → 30s sleep  + WiFi ON
#define VOLT_HIGH             4.0f  // >4.0V  → 60s sleep  + WiFi ON
#define VOLT_MODERATE         3.5f  // >3.5V  → 120s sleep, WiFi OFF
#define VOLT_LOW              3.0f  // >3.0V  → 300s sleep, WiFi OFF
// Anything ≤ 3.0V → 600s emergency sleep, WiFi OFF

// ── AMS1117-3.3 Dropout Warning ──────────────────────────────────────────────
// AMS1117 needs ~1.2V headroom → output sags below ~4.5V input
// A warning flag is written to the CSV log when this happens
#define VOLT_LDO_WARNING      4.5f

// ── Sleep Durations (microseconds for esp_deep_sleep_start) ──────────────────
#define SLEEP_FULL_US         30000000ULL   //  30 seconds
#define SLEEP_HIGH_US         60000000ULL   //  60 seconds
#define SLEEP_MODERATE_US    120000000ULL   //   2 minutes
#define SLEEP_LOW_US         300000000ULL   //   5 minutes
#define SLEEP_CRITICAL_US    600000000ULL   //  10 minutes

// ── Wind Speed Measurement ───────────────────────────────────────────────────
#define WIND_PULSE_WINDOW_MS  3000          // Count pulses for 3 seconds
// CALIBRATION PLACEHOLDER — update after field calibration vs MUBAS reference
#define WIND_CAL_FACTOR       0.18f         // km/h per RPM (1 magnet per revolution)

// ── ADC Noise Reduction ───────────────────────────────────────────────────────
#define ADC_SAMPLES           20            // Average 20 readings to reduce noise
#define ADC_REF_VOLTAGE       3.3f          // ESP32 ADC reference voltage
#define ADC_RESOLUTION        4095.0f       // 12-bit ADC
#define VOLTAGE_DIVIDER_RATIO 2.0f          // 100k / (100k + 100k)

// ── Supercapacitor Specs ──────────────────────────────────────────────────────
#define SUPERCAP_CAPACITANCE  5.0f          // 2x 10F/2.5V in series = 5F/5V
#define SUPERCAP_VMIN         3.0f          // Cutoff — below this no usable energy

// ── SD Card Logging ──────────────────────────────────────────────────────────
#define SD_LOG_FILENAME       "/windlog.csv"
#define CSV_HEADER            "timestamp,wind_speed_ms,wind_speed_kmh,voltage_v,energy_j,ldo_ok,pwr_state"

// ── WiFi ──────────────────────────────────────────────────────────────────────
// TODO: Replace with real credentials before deployment
#define WIFI_SSID             "Andrea"
#define WIFI_PASSWORD         "Ast0n231"
#define WIFI_TIMEOUT_MS       10000          // Give up connecting after 10 seconds

// ── Supabase ──────────────────────────────────────────────────────────────────
// TODO: Replace with your actual Supabase project URL and anon key
#define SUPABASE_URL          "https://lvxzzrwfqxmhwjraallw.supabase.co"
#define SUPABASE_API_KEY      "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJpc3MiOiJzdXBhYmFzZSIsInJlZiI6Imx2eHp6cndmcXhtaHdqcmFhbGx3Iiwicm9sZSI6ImFub24iLCJpYXQiOjE3ODE4MDkyNTcsImV4cCI6MjA5NzM4NTI1N30.hwS_2K4Km2uhYXsUWAoCoFPtlX9uqMLKiVJTSXDP3y0"

// ── Serial ────────────────────────────────────────────────────────────────────
#define SERIAL_BAUD           115200
