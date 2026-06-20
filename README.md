# MUBAS Self-Powered Anemometer — Firmware

**Andrea Aston (BECE/21/SS/002) & Stefano Chikalipo (BEEE/21/SS/002)**  
Electronics and Computer Engineering | MUBAS | Final Year Project 2026

## Quick Start

1. Install VS Code + PlatformIO extension
2. Open this folder in VS Code
3. Edit `src/config.h` — add WiFi credentials and Supabase URL
4. To test a single module: comment out `main.cpp` contents and include the relevant test file
5. `PlatformIO: Upload` to flash, `PlatformIO: Monitor` to view Serial output

## Module Testing Order

Run each test in isolation before integrating:

| Step | File | What to test |
|------|------|-------------|
| 1 | test_power_manager.cpp | Potentiometer on GPIO34, verify state transitions |
| 2 | test_wind_sensor.cpp   | Tap GPIO4 to GND, verify pulse counting |
| 3 | test_sd_logger.cpp     | Write 5 entries, verify CSV on PC |
| 4 | test_rtc — inline      | Check timestamp prints correctly |
| 5 | main.cpp               | Full wake cycle on Serial Monitor |

## Remote Calibration

`WIND_CAL_FACTOR` in `config.h` (0.18 km/h per RPM) is only the **cold-boot
default**. Once the dashboard's Supabase `device_config` table exists
(`scripts/create-device-config.sql` in the dashboard repo), the device syncs
its calibration factor from there on every WiFi-connected wake cycle —
update it from the Settings page in the dashboard, no re-flash needed.

The synced value is stored in ESP32 RTC memory (`remote_config.cpp` →
`wind_sensor.cpp`'s `_cal_factor`), which survives deep sleep, so it stays
current through WiFi-off cycles too. Only a full power-cycle (not a deep
sleep wake) resets it back to the `config.h` default — so after field
calibration, update `WIND_CAL_FACTOR` in `config.h` as well, so a fresh
power-on still starts from the right value rather than the old placeholder.

## Pin Summary

| Pin  | Function |
|------|----------|
| 4    | Hall Effect Sensor (A3144) |
| 34   | ADC — Supercap Voltage Divider |
| 5    | SD Card CS (SPI) |
| 21   | I2C SDA — DS3231 RTC |
| 22   | I2C SCL — DS3231 RTC |
| 23   | SD MOSI (SPI default) |
| 19   | SD MISO (SPI default) |
| 18   | SD SCK  (SPI default) |
