#include "wifi_uploader.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "config.h"
#include "power_manager.h"

bool wifi_connect() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("[WIFI] Connecting");
    uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start > WIFI_TIMEOUT_MS) {
            Serial.println(" TIMEOUT — giving up");
            WiFi.disconnect(true);
            WiFi.mode(WIFI_OFF);
            return false;
        }
        delay(100);
        Serial.print(".");
    }
    Serial.printf(" OK (%s)\n", WiFi.localIP().toString().c_str());
    return true;
}

void wifi_disconnect() {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    delay(100);  // Let radio fully power down before sleep
}

bool wifi_is_connected() {
    return WiFi.status() == WL_CONNECTED;
}

bool wifi_upload_entry(const LogEntry& entry) {
    if (!wifi_is_connected()) return false;

    HTTPClient http;
    http.begin(SUPABASE_URL);
    http.addHeader("Content-Type",  "application/json");
    http.addHeader("apikey",        SUPABASE_API_KEY);
    http.addHeader("Authorization", String("Bearer ") + SUPABASE_API_KEY);
    http.addHeader("Prefer",        "return=minimal");  // Don't return row data, saves bandwidth

    StaticJsonDocument<256> doc;
    doc["timestamp"]      = entry.timestamp;
    doc["wind_speed_ms"]  = entry.wind_speed_ms;
    doc["wind_speed_kmh"] = entry.wind_speed_kmh;
    doc["voltage_v"]      = entry.voltage;
    doc["energy_j"]       = entry.energy_joules;
    doc["ldo_ok"]         = entry.ldo_ok;
    doc["pwr_state"]      = pm_state_to_string(entry.pwr_state);

    String body;
    serializeJson(doc, body);

    int code = http.POST(body);
    http.end();

    if (code == 201) {
        Serial.println("[WIFI] Supabase upload OK");
        return true;
    }
    Serial.printf("[WIFI] Supabase upload FAILED — HTTP %d\n", code);
    return false;
}
