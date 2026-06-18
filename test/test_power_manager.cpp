/**
 * TEST 1: power_manager isolation test
 * ─────────────────────────────────────
 * TO USE:
 *   - Comment out everything in main.cpp and paste this into setup()/loop()
 *     OR rename this file temporarily to main.cpp for testing
 *   - Connect a 10k potentiometer: outer pins to 3.3V and GND, wiper to GPIO34
 *   - Open Serial Monitor at 115200 baud
 *   - Slowly turn the pot and watch state transitions
 *
 * EXPECTED STATE TRANSITIONS (pot sweeps 0 → 3.3V → represents 0 → 5V supercap):
 *   ADC reads 0.0V  → supercap ~0.0V → PWR_CRITICAL
 *   ADC reads 1.5V  → supercap ~3.0V → PWR_CRITICAL / PWR_LOW boundary
 *   ADC reads 1.75V → supercap ~3.5V → PWR_LOW / PWR_MODERATE boundary
 *   ADC reads 2.0V  → supercap ~4.0V → PWR_MODERATE / PWR_HIGH boundary
 *   ADC reads 2.25V → supercap ~4.5V → PWR_HIGH / PWR_FULL boundary
 *   ADC reads 2.5V  → supercap ~5.0V → PWR_FULL
 */

#include <Arduino.h>
#include "power_manager.h"

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("=== POWER MANAGER ISOLATION TEST ===");
    Serial.println("Potentiometer on GPIO34 | Wiper = signal, Outers = 3.3V & GND");
    Serial.println("─────────────────────────────────────────────────────────────");
}

void loop() {
    PowerReading r = pm_read_power();
    Serial.printf("Vraw:%.3fV | State:%-8s | Energy:%5.1fJ | WiFi:%-3s | LDO:%s\n",
                  r.voltage,
                  pm_state_to_string(r.state).c_str(),
                  r.energy_joules,
                  r.wifi_allowed ? "ON"  : "OFF",
                  r.ldo_healthy  ? "OK"  : "WARN");
    delay(500);
}
