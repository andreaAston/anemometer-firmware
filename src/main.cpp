// Power-aware anemometer logger:
// 2N3906 gated rail supplies the RTC, SD card and Hall sensor.
// Measurements and logging run only while the rail has enough supercap voltage.

#include <Arduino.h>
#include <SPI.h>
#include <SD.h>
#include <ThreeWire.h>
#include <RtcDS1302.h>
#include <esp_sleep.h>
#include "config.h"
#include "sd_logger.h"
#include "wifi_uploader.h"
#include "remote_config.h"
#include "wind_sensor.h"

ThreeWire rtcWire(PIN_RTC_DAT, PIN_RTC_CLK, PIN_RTC_RST);
RtcDS1302<ThreeWire> rtc(rtcWire);

volatile uint32_t pulseCount = 0;
volatile uint32_t lastPulseUs = 0;
portMUX_TYPE pulseMux = portMUX_INITIALIZER_UNLOCKED;

float capV = 0;
bool sdOk = false;
const char* sdErr = "";

enum LoggingTier {
    LOG_PAUSED,
    LOG_LOW,
    LOG_MODERATE,
    LOG_HIGH,
    LOG_FULL
};

RTC_DATA_ATTR LoggingTier loggingTier = LOG_PAUSED;

static const int QMAX = 6;
RTC_DATA_ATTR char queueLines[QMAX][72];
RTC_DATA_ATTR int qCount = 0;

const char* loggingTierName(LoggingTier tier) {
    switch (tier) {
        case LOG_LOW: return "LOW";
        case LOG_MODERATE: return "MODERATE";
        case LOG_HIGH: return "HIGH";
        case LOG_FULL: return "FULL";
        default: return "PAUSED";
    }
}

void updateLoggingTier(float voltage) {
    const float halfBand = VOLTAGE_HYSTERESIS_V / 2.0f;
    LoggingTier previousTier = loggingTier;

    for (uint8_t i = 0; i < 5; i++) {
        LoggingTier nextTier = loggingTier;

        switch (loggingTier) {
            case LOG_PAUSED:
                if (voltage >= MIN_LOG_V + VOLTAGE_HYSTERESIS_V) {
                    nextTier = LOG_LOW;
                }
                break;
            case LOG_LOW:
                if (voltage < MIN_LOG_V) {
                    nextTier = LOG_PAUSED;
                } else if (voltage >= VOLT_MODERATE + halfBand) {
                    nextTier = LOG_MODERATE;
                }
                break;
            case LOG_MODERATE:
                if (voltage < MIN_LOG_V) {
                    nextTier = LOG_PAUSED;
                } else if (voltage >= VOLT_HIGH + halfBand) {
                    nextTier = LOG_HIGH;
                } else if (voltage < VOLT_MODERATE - halfBand) {
                    nextTier = LOG_LOW;
                }
                break;
            case LOG_HIGH:
                if (voltage < MIN_LOG_V) {
                    nextTier = LOG_PAUSED;
                } else if (voltage >= VOLT_FULL + halfBand) {
                    nextTier = LOG_FULL;
                } else if (voltage < VOLT_HIGH - halfBand) {
                    nextTier = LOG_MODERATE;
                }
                break;
            case LOG_FULL:
                if (voltage < MIN_LOG_V) {
                    nextTier = LOG_PAUSED;
                } else if (voltage < VOLT_FULL - halfBand) {
                    nextTier = LOG_HIGH;
                }
                break;
        }

        if (nextTier == loggingTier) break;
        loggingTier = nextTier;
    }

    if (loggingTier != previousTier) {
        Serial.printf("[POWER] %s -> %s at %.2f V\n",
                      loggingTierName(previousTier),
                      loggingTierName(loggingTier), voltage);
    }
}

bool wifiAllowedForTier() {
    return loggingTier == LOG_MODERATE ||
           loggingTier == LOG_HIGH ||
           loggingTier == LOG_FULL;
}

unsigned long logIntervalMs() {
    switch (loggingTier) {
        case LOG_LOW: return 60000UL;
        case LOG_MODERATE: return 30000UL;
        case LOG_HIGH:
        case LOG_FULL: return 15000UL;
        default: return 0;
    }
}

unsigned long sampleWindowMs() {
    switch (loggingTier) {
        case LOG_LOW: return 4000UL;
        case LOG_MODERATE: return 6000UL;
        case LOG_HIGH:
        case LOG_FULL: return 10000UL;
        default: return 0;
    }
}

PowerState powerStateForTier() {
    switch (loggingTier) {
        case LOG_LOW: return PWR_LOW;
        case LOG_MODERATE: return PWR_MODERATE;
        case LOG_HIGH: return PWR_HIGH;
        case LOG_FULL: return PWR_FULL;
        default: return PWR_CRITICAL;
    }
}

void enterDeepSleep() {
    uint64_t sleepMs = logIntervalMs();
    if (sleepMs == 0) sleepMs = 60000UL;

    Serial.printf("[SLEEP] Deep sleeping for %llu seconds\n",
                  sleepMs / 1000ULL);
    Serial.flush();
    esp_sleep_enable_timer_wakeup(sleepMs * 1000ULL);
    esp_deep_sleep_start();
}

void IRAM_ATTR onPulse() {
    uint32_t nowUs = micros();
    if (nowUs - lastPulseUs >= HALL_DEBOUNCE_US) {
        pulseCount++;
        lastPulseUs = nowUs;
    }
}

void setRailPower(bool on) {
    digitalWrite(PIN_BJT_GATE, on ? LOW : HIGH);
}

void parkPins() {
    pinMode(PIN_RTC_CLK, OUTPUT); digitalWrite(PIN_RTC_CLK, LOW);
    pinMode(PIN_RTC_RST, OUTPUT); digitalWrite(PIN_RTC_RST, LOW);
    pinMode(PIN_RTC_DAT, OUTPUT); digitalWrite(PIN_RTC_DAT, LOW);
    pinMode(PIN_SD_CS, OUTPUT); digitalWrite(PIN_SD_CS, LOW);
    pinMode(PIN_SD_SCK, OUTPUT); digitalWrite(PIN_SD_SCK, LOW);
    pinMode(PIN_SD_MOSI, OUTPUT); digitalWrite(PIN_SD_MOSI, LOW);
    pinMode(PIN_SD_MISO, INPUT);
    pinMode(PIN_HALL_SENSOR, INPUT);
}

void railOn() {
    setRailPower(true);
    delay(RAIL_SETTLE_MS);
}

void railOff() {
    parkPins();
    setRailPower(false);
}

float readCapVolts() {
    uint32_t sum = 0;
    for (int i = 0; i < 16; i++) {
        sum += analogReadMilliVolts(PIN_VOLTAGE_DIVIDER);
        delayMicroseconds(250);
    }
    return (sum / 16.0f / 1000.0f) * DIVIDER_RATIO;
}

bool countPulses(unsigned long windowMs, uint32_t& pulses, float& windowS) {
    portENTER_CRITICAL(&pulseMux);
    pulseCount = 0;
    lastPulseUs = 0;
    portEXIT_CRITICAL(&pulseMux);

    pinMode(PIN_HALL_SENSOR, INPUT_PULLUP);
    delay(5);
    attachInterrupt(digitalPinToInterrupt(PIN_HALL_SENSOR), onPulse, FALLING);

    unsigned long start = millis();
    unsigned long lastCheck = start;
    bool ok = true;

    while (millis() - start < windowMs) {
        delay(20);
        if (millis() - lastCheck >= 500) {
            lastCheck = millis();
            if (readCapVolts() < ABORT_V) {
                ok = false;
                break;
            }
        }
    }

    detachInterrupt(digitalPinToInterrupt(PIN_HALL_SENSOR));
    portENTER_CRITICAL(&pulseMux);
    pulses = pulseCount;
    portEXIT_CRITICAL(&pulseMux);
    windowS = (millis() - start) / 1000.0f;
    return ok;
}

bool timeLooksValid(const RtcDateTime& t) {
    return t.Year() >= 2024 && t.Year() <= 2099 &&
           t.Month() >= 1 && t.Month() <= 12 &&
           t.Day() >= 1 && t.Day() <= 31 &&
           t.Hour() < 24 && t.Minute() < 60 && t.Second() < 60;
}

bool readTimestamp(char* out, size_t n) {
    rtc.Begin();
    bool wasWriteProtected = rtc.GetIsWriteProtected();
    bool wasRunning = rtc.GetIsRunning();
    RtcDateTime t = rtc.GetDateTime();
    RtcDateTime compiledLocal(__DATE__, __TIME__);

    bool setBuildTime = !timeLooksValid(t) || t < compiledLocal;
    if (!wasRunning || setBuildTime) {
        if (wasWriteProtected) rtc.SetIsWriteProtected(false);
        if (!wasRunning) rtc.SetIsRunning(true);
        if (setBuildTime) rtc.SetDateTime(compiledLocal);
        if (wasWriteProtected) rtc.SetIsWriteProtected(true);
        t = rtc.GetDateTime();
    }

    if (timeLooksValid(t)) {
        RtcDateTime localTime = t;
        int32_t offset = LOCAL_UTC_OFFSET_SECONDS;
        uint32_t offsetMagnitude = offset < 0
                                       ? static_cast<uint32_t>(-offset)
                                       : static_cast<uint32_t>(offset);
        char offsetSign = offset < 0 ? '-' : '+';
        snprintf(out, n, "%04u-%02u-%02uT%02u:%02u:%02u%c%02lu:%02lu",
                 localTime.Year(), localTime.Month(), localTime.Day(),
                 localTime.Hour(), localTime.Minute(), localTime.Second(),
                 offsetSign,
                 static_cast<unsigned long>(offsetMagnitude / 3600),
                 static_cast<unsigned long>((offsetMagnitude % 3600) / 60));
        return true;
    }

    snprintf(out, n, "RTC_ERR");
    return false;
}

bool mountSd() {
    SD.end();
    pinMode(PIN_SD_CS, OUTPUT);
    digitalWrite(PIN_SD_CS, HIGH);
    SPI.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
    sdOk = SD.begin(PIN_SD_CS, SPI, SD_SPI_FREQUENCY);
    return sdOk;
}

void sdRelease() {
    SD.end();
    SPI.end();
    sdOk = false;
}

void enqueue(const char* line) {
    if (qCount == QMAX) {
        for (int i = 1; i < QMAX; i++) {
            strcpy(queueLines[i - 1], queueLines[i]);
        }
        qCount--;
    }

    strncpy(queueLines[qCount], line, sizeof(queueLines[0]) - 1);
    queueLines[qCount][sizeof(queueLines[0]) - 1] = 0;
    qCount++;
}

bool flushQueue() {
    if (!sdOk && !mountSd()) {
        sdErr = "mount";
        return false;
    }

    bool isNew = !SD.exists(LOG_FILE);
    File f = SD.open(LOG_FILE, FILE_APPEND);
    if (!f) {
        sdErr = "open";
        sdOk = false;
        return false;
    }

    if (isNew) f.println("timestamp,supercap_V,pulses,window_s,pulses_per_s");
    for (int i = 0; i < qCount; i++) {
        if (f.println(queueLines[i]) == 0) {
            f.close();
            sdErr = "write";
            sdOk = false;
            return false;
        }
    }

    f.close();
    qCount = 0;
    return true;
}

void logRecord() {
    float voltage = capV;
    unsigned long windowMs = sampleWindowMs();
    uint32_t pulses = 0;
    float windowS = 0;
    char timestamp[32];

    railOn();

    if (!countPulses(windowMs, pulses, windowS)) {
        sdRelease();
        railOff();
        Serial.println("ABORT: supercap sagged during window");
        return;
    }

    bool timestampValid = readTimestamp(timestamp, sizeof(timestamp));

    float pulsesPerSecond = windowS > 0 ? pulses / windowS : 0.0f;
    float windSpeedKmh = pulsesPerSecond * 60.0f * wind_get_cal_factor();
    float windSpeedMs = windSpeedKmh / 3.6f;
    float usableEnergy = 0.5f * SUPERCAP_CAPACITANCE *
                         (voltage * voltage - SUPERCAP_VMIN * SUPERCAP_VMIN);

    LogEntry entry;
    entry.timestamp = String(timestamp);
    entry.wind_speed_ms = windSpeedMs;
    entry.wind_speed_kmh = windSpeedKmh;
    entry.voltage = voltage;
    entry.energy_joules = max(usableEnergy, 0.0f);
    entry.ldo_ok = voltage >= VOLT_LDO_WARNING;
    entry.pwr_state = powerStateForTier();

    char line[72];
    snprintf(line, sizeof(line), "%s,%.2f,%lu,%.1f,%.3f",
             timestamp, voltage, (unsigned long)pulses, windowS,
             pulsesPerSecond);
    enqueue(line);

    bool saved = flushQueue();
    sdRelease();
    railOff();

    if (saved) {
        Serial.printf("%s | %.2f V | %lu pulses/%.1fs | next %lus%s\n",
                      timestamp, voltage, (unsigned long)pulses, windowS,
                      logIntervalMs() / 1000UL,
                      voltage >= CHARGE_CEILING_V ? " | OVER CEILING" : "");
    } else {
        Serial.printf("SD ERROR (%s) - %d record(s) queued\n", sdErr, qCount);
    }

    if (wifiAllowedForTier()) {
        if (wifi_connect()) {
            if (timestampValid) {
                wifi_upload_entry(entry);
            } else {
                Serial.println("[WIFI] Upload skipped — invalid RTC timestamp");
            }

            float cal = wind_get_cal_factor();
            if (remote_config_sync(cal)) {
                wind_set_cal_factor(cal);
                Serial.printf("[CFG]  Applied for next cycle: %.3f\n", cal);
            }

            wifi_disconnect();
        }
    } else {
        Serial.println("[WIFI] Skipped — LOW tier; using SD logging only");
    }
}

void setup() {
    Serial.begin(SERIAL_BAUD);
    delay(500);

    pinMode(PIN_BJT_GATE, OUTPUT);
    setRailPower(false);
    parkPins();
    analogSetPinAttenuation(PIN_VOLTAGE_DIVIDER, ADC_11db);

    capV = readCapVolts();
    updateLoggingTier(capV);
    Serial.println("Logger started");
}

void loop() {
    if (loggingTier != LOG_PAUSED) {
        logRecord();
    } else {
        Serial.printf("[POWER] Logging paused at %.2f V\n", capV);
    }

    enterDeepSleep();
}
