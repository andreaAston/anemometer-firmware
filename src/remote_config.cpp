#include "remote_config.h"
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include "config.h"

// Builds the GET URL from the configured local readings endpoint.
// (see config.h), so we derive the device_config endpoint from the same base
// rather than hardcoding a second full URL.
static String build_config_url() {
    String base = String(LOCAL_SUPABASE_URL);
    int restIndex = base.indexOf("/rest/v1/");
    if (restIndex < 0) return "";  // Malformed local Supabase URL
    String root = base.substring(0, restIndex);
    return root + "/rest/v1/device_config?id=eq.1&select=wind_cal_factor";
}

bool remote_config_sync(float& cal_factor_inout) {
    String url = build_config_url();
    if (url.length() == 0) {
        Serial.println("[CFG]  Malformed LOCAL_SUPABASE_URL, skipping remote config");
        return false;
    }

    HTTPClient http;
    http.begin(url);
    http.addHeader("apikey", LOCAL_SUPABASE_ANON_KEY);
    http.addHeader("Authorization", String("Bearer ") + LOCAL_SUPABASE_ANON_KEY);
    http.setTimeout(5000);  // Don't let a slow config fetch eat into the energy budget

    int code = http.GET();
    if (code != 200) {
        Serial.printf("[CFG]  Fetch failed (HTTP %d), keeping cal_factor=%.3f\n",
                      code, cal_factor_inout);
        http.end();
        return false;
    }

    String payload = http.getString();
    http.end();

    // Response is a JSON array: [{"wind_cal_factor": 0.18}]
    StaticJsonDocument<128> doc;
    DeserializationError err = deserializeJson(doc, payload);
    if (err || !doc.is<JsonArray>() || doc.size() == 0) {
        Serial.println("[CFG]  Parse failed, keeping current cal_factor");
        return false;
    }

    float fetched = doc[0]["wind_cal_factor"] | -1.0f;
    if (fetched <= 0.0f || fetched >= 5.0f) {
        Serial.printf("[CFG]  Rejected out-of-range value: %.3f\n", fetched);
        return false;
    }

    if (fabs(fetched - cal_factor_inout) < 0.0001f) {
        // Unchanged — nothing to do, don't spam the log
        return false;
    }

    Serial.printf("[CFG]  Updated cal_factor: %.3f -> %.3f\n", cal_factor_inout, fetched);
    cal_factor_inout = fetched;
    return true;
}
