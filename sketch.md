# GPSDO Project Sketch

## Overview
- PlatformIO Arduino project for an ESP32-based GPS Disciplined Oscillator (Trimble Thunderbolt).
- Primary entrypoints: `platformio.ini`, `src/main.cpp`, `include/secrets.h`.
- Hardware: Thunderbolt TSIP over UART + Futaba VFD display.

## Current Behavior
- Reads Thunderbolt timing/status over UART.
- Keeps ESP32 RTC + TimeLib synced to GPS time.
- Serves NTP over UDP port 123.
- Advertises the NTP service with mDNS and DHCP hostname support.
- Displays centered time (`HH:MM:SS`) on the top VFD row and centered date (`MM/DD/YYYY`) on the bottom row.
- Serves a simple WebUI status page for receiver, location, and station metadata.
- Exposes a shared command list over Serial and the WebUI for status queries, live serial modes, Thunderbolt requests, and reboot.

## Completion Status
- `platformio.ini` is the source of truth for the PlatformIO build, default env, and library dependencies.
- `include/secrets.h` is the expected local config header.
- `src/main.cpp` is the active firmware implementation.
- `SomerledDesign/Thunderbolt` in `lib_deps` is the active Thunderbolt source of truth; the archived local backup is reference-only.
- Milestones 1, 2, and 3 are complete in code and documented in `handoff.md`.
- Milestone 4 now uses a fixed clock display on the VFD, with the non-clock metadata moved to the WebUI.
- Milestone 5 has started with a minimal read-only WebUI.

## Milestones (Recommended)
1) Confirm display works and verify serial input from Thunderbolt plus serial output from the ESP32. [COMPLETE]
2) NTP service discoverable on the LAN with a configurable hostname (mDNS + DHCP hostname). [COMPLETE]
3) NTP quality signaling adjusts stratum and leap indicator based on Thunderbolt lock/health. [COMPLETE]
4) Simplify the VFD to centered time/date and move status/location metadata to the WebUI. [COMPLETE]
5) Add WebUI for displaying loop data and sending commands to the ESP-32. [READ-ONLY STATUS + COMMAND HOOKS IMPLEMENTED]

## Notes / Assumptions
- Default PlatformIO environment is `wemos_d1_mini32_OTA`; the non-OTA env remains available for direct serial upload.
- `wifi_hostname` in `include/secrets.h` is the user-configurable hostname.
- Thunderbolt warm-up plus self-survey can take 15-60+ minutes before GPS lock and valid date/time; performance improves over days of continuous operation.
- GitHub Thunderbolt additions that matter to this firmware are documented in `README.md` and `handoff.md`: request helpers, raw-byte callback, expanded report stats, reduced unknown-report noise, `0x6D` satellite-count parsing, and `0x46` health validation.
