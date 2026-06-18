#include "power_manager.h"

// Average multiple ADC reads to fight ESP32 ADC nonlinearity
float pm_read_voltage_raw() {
    long sum = 0;
    for (int i = 0; i < ADC_SAMPLES; i++) {
        sum += analogRead(PIN_VOLTAGE_DIVIDER);
        delay(2);
    }
    float adc_avg     = (float)sum / ADC_SAMPLES;
    float adc_voltage = (adc_avg / ADC_RESOLUTION) * ADC_REF_VOLTAGE;
    // Multiply by divider ratio to recover actual supercap voltage
    return adc_voltage * VOLTAGE_DIVIDER_RATIO;
}

PowerReading pm_read_power() {
    PowerReading r;
    r.voltage = pm_read_voltage_raw();

    // Usable energy formula: E = 0.5 * C * (V^2 - Vmin^2)
    float v_sq    = r.voltage * r.voltage;
    float vmin_sq = SUPERCAP_VMIN * SUPERCAP_VMIN;
    float usable  = 0.5f * SUPERCAP_CAPACITANCE * (v_sq - vmin_sq);
    r.energy_joules = max(usable, 0.0f);

    r.ldo_healthy = (r.voltage >= VOLT_LDO_WARNING);

    if      (r.voltage > VOLT_FULL)     r.state = PWR_FULL;
    else if (r.voltage > VOLT_HIGH)     r.state = PWR_HIGH;
    else if (r.voltage > VOLT_MODERATE) r.state = PWR_MODERATE;
    else if (r.voltage > VOLT_LOW)      r.state = PWR_LOW;
    else                                r.state = PWR_CRITICAL;

    r.wifi_allowed = (r.state == PWR_FULL || r.state == PWR_HIGH);
    return r;
}

uint64_t pm_get_sleep_duration(PowerState state) {
    switch (state) {
        case PWR_FULL:     return SLEEP_FULL_US;
        case PWR_HIGH:     return SLEEP_HIGH_US;
        case PWR_MODERATE: return SLEEP_MODERATE_US;
        case PWR_LOW:      return SLEEP_LOW_US;
        case PWR_CRITICAL: return SLEEP_CRITICAL_US;
        default:           return SLEEP_CRITICAL_US;
    }
}

void pm_enter_deep_sleep(uint64_t duration_us) {
    Serial.printf(">>> Sleeping %.0f seconds\n\n", duration_us / 1e6);
    Serial.flush();
    esp_sleep_enable_timer_wakeup(duration_us);
    esp_deep_sleep_start();
    // Never reaches here
}

String pm_state_to_string(PowerState state) {
    switch (state) {
        case PWR_FULL:     return "FULL";
        case PWR_HIGH:     return "HIGH";
        case PWR_MODERATE: return "MODERATE";
        case PWR_LOW:      return "LOW";
        case PWR_CRITICAL: return "CRITICAL";
        default:           return "UNKNOWN";
    }
}
