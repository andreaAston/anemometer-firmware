/**
 * TEST 2: wind_sensor isolation test
 * ────────────────────────────────────
 * WITHOUT HARDWARE:
 *   - Connect a jumper from GPIO4 to a spare GPIO (e.g. GPIO2)
 *   - Add this to setup(): pinMode(2, OUTPUT);
 *   - Tap GPIO2 to GND rapidly with another jumper to simulate pulses
 *   - Or toggle GPIO2 in a second task at a known frequency
 *
 * WITH HARDWARE (A3144 + magnet):
 *   - Spin the anemometer shaft by hand slowly and quickly
 *   - Verify speed_ms increases with faster spinning
 *
 * EXPECTED OUTPUT at ~10 pulses over 3 seconds:
 *   Pulses:10 | 3000ms | RPS:3.33 | RPM:200 | Speed:36.0 km/h | 10.0 m/s
 *   (these numbers will only be accurate after WIND_CAL_FACTOR calibration)
 */

#include <Arduino.h>
#include "wind_sensor.h"

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("=== WIND SENSOR ISOLATION TEST ===");
    Serial.println("Tap GPIO4 to GND to simulate pulses (or spin anemometer)");
    Serial.println("3-second measurement window per reading");
    Serial.println("────────────────────────────────────");
    wind_init();
}

void loop() {
    Serial.println("Measuring (3s window)...");
    WindReading r = wind_measure();
    Serial.printf("Pulses:%-4d | Window:%-5dms | Speed: %.3f m/s (%.2f km/h)\n",
                  r.pulse_count, r.window_ms, r.speed_ms, r.speed_kmh);
    Serial.println("────────────────────────────────────");
    delay(500);
}
