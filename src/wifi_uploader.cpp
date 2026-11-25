#include "wifi_uploader.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <string.h>
#include "config.h"
#include "power_manager.h"

bool wifi_connect() {
    if (strchr(LOCAL_SUPABASE_URL, '<') != NULL ||
        strcmp(LOCAL_SUPABASE_ANON_KEY, "REPLACE_WITH_LOCAL_ANON_KEY") == 0) {
        Serial.println("[WIFI] Configure local Supabase URL and anon key first");
        return false;
    }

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
    delay(100);
}

bool wifi_is_connected() {
    return WiFi.status() == WL_CONNECTED;
}

bool wifi_upload_entry(const LogEntry& entry) {
    if (!wifi_is_connected()) {
        Serial.println("[WIFI] Upload skipped — not connected");
        return false;
    }

    HTTPClient http;
    http.setTimeout(5000);
    if (!http.begin(LOCAL_SUPABASE_URL)) {
        Serial.println("[WIFI] Invalid local Supabase URL");
        return false;
    }

    http.addHeader("Content-Type", "application/json");
    http.addHeader("apikey", LOCAL_SUPABASE_ANON_KEY);
    http.addHeader("Authorization", String("Bearer ") + LOCAL_SUPABASE_ANON_KEY);
    http.addHeader("Prefer", "return=minimal");

    StaticJsonDocument<256> doc;
    doc["timestamp"] = entry.timestamp;
    doc["wind_speed_ms"] = entry.wind_speed_ms;
    doc["wind_speed_kmh"] = entry.wind_speed_kmh;
    doc["voltage_v"] = entry.voltage;
    doc["energy_j"] = entry.energy_joules;
    doc["ldo_ok"] = entry.ldo_ok;
    doc["pwr_state"] = pm_state_to_string(entry.pwr_state);

    String body;
    serializeJson(doc, body);

    int code = http.POST(body);
    if (code >= 200 && code < 300) {
        Serial.printf("[WIFI] Local Supabase upload OK (HTTP %d)\n", code);
        http.end();
        return true;
    }

    Serial.printf("[WIFI] Local Supabase upload FAILED — HTTP %d", code);
    if (code > 0) {
        Serial.printf(": %s", http.getString().c_str());
    }
    Serial.println();
    http.end();
    return false;
}
