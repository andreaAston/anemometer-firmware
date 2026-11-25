#pragma once

// ═══════════════════════════════════════════════════════════════════════
//  MUBAS Self-Powered Anemometer — Central Configuration
//  Andrea Aston (BECE/21/SS/002) & Stefano Chikalipo (BEEE/21/SS/002)
//  All constants live HERE. Never hardcode values in other files.
// ═══════════════════════════════════════════════════════════════════════

// ── Pin Definitions ──────────────────────────────────────────────────────────
#define PIN_HALL_SENSOR       25    // A3144 Hall effect sensor output
#define PIN_VOLTAGE_DIVIDER   34    // ADC — supercap voltage divider (input-only pin)
#define PIN_BJT_GATE          27    // 2N3906 PNP gate, LOW=rail ON
#define PIN_SD_CS             4     // SD card SPI chip select
#define PIN_SD_SCK            16
#define PIN_SD_MISO           17
#define PIN_SD_MOSI           15
#define PIN_RTC_DAT           26
#define PIN_RTC_CLK           14
#define PIN_RTC_RST           33

// RTC stores UTC; Malawi local time is UTC+2 and does not observe DST.
#define LOCAL_UTC_OFFSET_SECONDS 7200

// ── Voltage Thresholds (actual supercap voltage in V) ────────────────────────
// Divider is 100k/100k so ADC sees exactly half the supercap voltage
// These values are the ACTUAL supercap voltages after back-calculation
#define VOLT_FULL             6.1f  // Alert before the nominal 6.2V clamp voltage
#define VOLT_HIGH             5.5f  // 5.50V–6.10V → 15s logging interval
#define VOLT_MODERATE         4.7f  // 4.70V–5.50V → 30s logging interval
#define VOLT_LOW              4.0f  // 4.00V–4.70V → 60s logging interval
#define VOLT_CRITICAL         3.8f  // Below 3.80V → abort during a sample
#define VOLTAGE_HYSTERESIS_V  0.10f // 100mV difference between rising/falling transitions

// ── AMS1117-3.3 Dropout Warning ──────────────────────────────────────────────
// Recorded as ldo_ok in each local database reading; AMS1117 needs ~1.2V headroom.
#define VOLT_LDO_WARNING      4.5f

// ── Sleep Durations (microseconds for esp_deep_sleep_start) ──────────────────
#define SLEEP_FULL_US         30000000ULL   //  30 seconds
#define SLEEP_HIGH_US         60000000ULL   //  60 seconds
#define SLEEP_MODERATE_US    120000000ULL   //   2 minutes
#define SLEEP_LOW_US         300000000ULL   //   5 minutes
#define SLEEP_CRITICAL_US    600000000ULL   //  10 minutes

// ── Wind Speed Measurement ───────────────────────────────────────────────────
#define WIND_PULSE_WINDOW_MS  3000          // Legacy module measurement window
// CALIBRATION PLACEHOLDER — update after field calibration vs MUBAS reference
#define WIND_CAL_FACTOR       0.18f         // km/h per RPM (1 magnet per revolution)

// ── ADC Noise Reduction ───────────────────────────────────────────────────────
#define ADC_SAMPLES           20            // Average 20 readings to reduce noise
#define ADC_REF_VOLTAGE       3.3f          // ESP32 ADC reference voltage
#define ADC_RESOLUTION        4095.0f       // 12-bit ADC
#define VOLTAGE_DIVIDER_RATIO 2.0f          // 100k / (100k + 100k)

// ── Supercapacitor Specs ──────────────────────────────────────────────────────
#define SUPERCAP_CAPACITANCE  3.33f         // 3x 10F/2.5V in series = 3.33F/7.5V
#define SUPERCAP_VMIN         3.0f          // Cutoff — below this no usable energy

// ── SD Card Logging ──────────────────────────────────────────────────────────
#define SD_LOG_FILENAME       "/windlog.csv"
#define CSV_HEADER            "timestamp,wind_speed_ms,wind_speed_kmh,voltage_v,energy_j,ldo_ok,pwr_state"

// ── WiFi ──────────────────────────────────────────────────────────────────────
// TODO: Replace with real credentials before deployment
#define WIFI_SSID             "Andrea1"
#define WIFI_PASSWORD         "Ast0n231"
#define WIFI_TIMEOUT_MS       10000          // Give up connecting after 10 seconds

// ── Local Supabase ────────────────────────────────────────────────────────────
// Use the computer's LAN IP, not localhost. The local sync worker handles cloud uploads.
#define LOCAL_SUPABASE_URL       "http://10.119.5.246:8000/rest/v1/readings"
#define LOCAL_SUPABASE_ANON_KEY  "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJyb2xlIjoiYW5vbiIsImlzcyI6InN1cGFiYXNlIiwiaWF0IjoxNzg3ODMyNTI5LCJleHAiOjIxMDMxOTI1Mjl9.CkQsfnbSII0iTJMwMkABvOAZz0ZbwXzWEqNp2Tpd04s"

// ── Serial ────────────────────────────────────────────────────────────────────
#define SERIAL_BAUD           115200

// ── Gated-Rail Test Firmware ─────────────────────────────────────────────────
#define DIVIDER_RATIO         2.0f
#define CHARGE_CEILING_V      VOLT_FULL
#define MIN_LOG_V             VOLT_LOW
#define ABORT_V               VOLT_CRITICAL
#define SD_SPI_FREQUENCY      400000UL
#define HALL_DEBOUNCE_US      200UL
#define RAIL_SETTLE_MS        150UL
#define LOG_FILE              "/anemometer.csv"
