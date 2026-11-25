# MUBAS Self-Powered Anemometer — Firmware

**Andrea Aston (BECE/21/SS/002) & Stefano Chikalipo (BEEE/21/SS/002)**  
Electronics and Computer Engineering | MUBAS | Final Year Project 2026

## Quick Start

1. Install VS Code + PlatformIO extension
2. Open this folder in VS Code
3. Edit `src/config.h` — set WiFi credentials, the local Supabase REST URL, and its anon key
4. To test a single module: comment out `main.cpp` contents and include the relevant test file
5. `PlatformIO: Upload` to flash, `PlatformIO: Monitor` to view Serial output

## Local Supabase Upload

The firmware keeps each measurement in the SD-card CSV and posts it to the
local Supabase `readings` table over WiFi. Set `LOCAL_SUPABASE_URL` in
`src/config.h` to the computer's LAN address, for example
`http://192.168.1.20:8000/rest/v1/readings` (do not use `localhost`), and set
`LOCAL_SUPABASE_ANON_KEY` to the local Docker stack's anon key. The endpoint
and key are checked at runtime; the firmware will report if either is still a
placeholder.

The payload matches the `readings` table fields: timestamp, calculated wind
speeds, voltage, estimated energy, LDO status, and power state. The local
dashboard reads from that database; the dashboard's sync worker is responsible
for copying local readings to cloud. If WiFi or local Supabase is unavailable,
the measurement remains in the SD CSV, but this firmware version does not
automatically replay previously missed uploads.

The DS1302 stores Malawi local wall time. Firmware timestamps include the
explicit `+02:00` offset, and the dashboard displays the device timestamp in
the `Africa/Blantyre` timezone, independent of the computer or browser
timezone.

When the RTC is invalid or earlier than the firmware build time, the firmware
initializes it from the computer's date/time embedded at build time
(`__DATE__`/`__TIME__`, in local time). A valid running RTC is not reset during
normal wake cycles. Set the computer clock before building and uploading; the
firmware cannot read the computer clock live over USB.

WiFi uploads are attempted only in MODERATE, HIGH, and FULL power tiers. In
the LOW tier, the firmware skips WiFi and uses the SD logging path to conserve
power. Below the logging cutoff, measurement and logging are paused.

After each wake cycle the ESP32 enters timer-based deep sleep: 60 seconds at
the LOW tier, 30 seconds at MODERATE, 15 seconds at HIGH/FULL, or 60 seconds
while logging is paused. The power tier and SD-write retry queue are kept in
RTC memory across deep-sleep wakes.

## Module Testing Order

Run each test in isolation before integrating:

| Step | File | What to test |
|------|------|-------------|
| 1 | test_power_manager.cpp | Potentiometer on GPIO34, verify state transitions |
| 2 | test_wind_sensor.cpp   | Tap GPIO4 to GND, verify pulse counting |
| 3 | test_sd_logger.cpp     | Write 5 entries, verify CSV on PC |
| 4 | main.cpp               | Full wake cycle on Serial Monitor |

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
