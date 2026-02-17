# GPSDO Project Sketch

## Overview
- PlatformIO Arduino project for an ESP32-based GPS Disciplined Oscillator (Trimble Thunderbolt).
- Primary entrypoints: `platformio.ini`, `src/main.cpp`, `src/secrets.h`.
- Hardware: Thunderbolt TSIP over UART + Futaba VFD display.

## Current Behavior
- Reads Thunderbolt timing/status over UART.
- Keeps ESP32 RTC + TimeLib synced to GPS time.
- Serves NTP over UDP port 123.
- Displays time/status on the VFD.

## Milestones (Recommended)
1) Confirm Display works, test serial input from thunderbolt, serial output from the esp32. [COMPLETE]
2) NTP service discoverable on LAN with a configurable hostname (mDNS + DHCP hostname). [COMPLETE]
  - Status report (serial & minimal HTTP in .data folder using SPLIFFS) for monitoring.
3) NTP quality signaling: adjust stratum/leap indicator based on Thunderbolt lock/health. [COMPLETE]
4) Configure display to include Lat: and Lon:  (line 1 and line 2 resectively).  This will be a time share.  So continuous loop from what we have now to lat: lon: and then we'll see where to go from there.
5) Add the frequency of the GPS DO to the timed diplay loop.  10,000,000.002002 Hz

## Notes / Assumptions
- ESP32 environment is `wemos_d1_mini32`.
- `wifi_hostname` in `src/secrets.h` is the user-configurable hostname.
- Thunderbolt warm-up + self-survey can take 15–60+ minutes before GPS lock and valid date/time; performance improves over days of continuous operation.
