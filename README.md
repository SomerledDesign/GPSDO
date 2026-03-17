# GPSDO (Trimble Thunderbolt + ESP32)

GPS disciplined oscillator project using a Trimble Thunderbolt receiver, an ESP32 (Wemos D1 mini),
and a Futaba NA202SD08FA VFD. The ESP32 reads TSIP timing data, keeps its RTC aligned to GPS,
serves NTP on the LAN, shows a centered clock/date on the VFD, and publishes status over a built-in WebUI.

## Current State
The active implementation is in `src/main.cpp` and the PlatformIO build is driven by `platformio.ini`.

Completed in code:
- Thunderbolt TSIP parsing over UART
- RTC and TimeLib sync from GPS time
- NTP server over UDP 123
- mDNS advertising `_ntp._udp` plus DHCP hostname support
- OTA support after WiFi and NTP are up
- VFD centered clock display with time on row 1 and date on row 2
- Built-in WebUI status page for receiver, location, and station metadata
- Shared command list available over Serial and the WebUI (`help`, `q`, `i`, `l`, `status`, `time`, `wifi`, `tbolt`, `req25`, `req26`, `req1f`, `req24`, `reboot`)
- GPS week rollover correction on the ESP32
- NTP unsynchronized response when GPS time/health is not valid

Still pending:
- Expand the WebUI beyond basic command hooks into a fuller control surface
- Long-term holdover calibration when GPS is lost
- Move hard-coded VFD/UART pin mappings out of `src/main.cpp`

## Build
```sh
pio run
```

Default environment is `wemos_d1_mini32_OTA` (see `platformio.ini`).

## Configuration
Create `include/secrets.h` (ignored by git) with WiFi credentials and station metadata:
```cpp
const char ssid[] = "YOUR_SSID";
const char password[] = "YOUR_PASSWORD";
const char wifi_hostname[] = "ntp";
const char station_callsign[] = "N0CALL";
const char arrl_section[] = "SECTION";
const char station_county[] = "COUNTY";
const char cq_zone[] = "00";
const char itu_zone[] = "00";
const char state[] = "ST";
const char country[] = "COUNTRY";
const char dxcc[] = "000";
```

With mDNS, the NTP server is reachable at `<wifi_hostname>.local` (for example, `ntp.local`).

## Notes
- GPS week rollover handling is done with the full Thunderbolt date/time fields plus ESP32-side correction.
- NTP stratum is currently 1 when the receiver is healthy and synchronized, and unsynchronized otherwise.
- WebUI is served from `/` and `/status` on the device hostname/IP.
- Serial console is quiet by default; use `I` for compact live status, `L` for detailed live status, and `Q` to return to quiet mode.
- Serial console accepts the same command list shown on the WebUI; type `help` after boot.
- `include/secrets.h.example` mirrors the expected local config shape.

## Thunderbolt Dependency Note
The project should use the GitHub dependency in `platformio.ini` (`SomerledDesign/Thunderbolt`) rather than the archived local backup.

Documented additions present in the GitHub copy and used by this project:
- Raw-byte callback hook for optional serial tracing
- Explicit request helpers for software version, GPS selection list, health, and additional status
- Expanded `ReportStats` counters/timestamps for software version, additional status, and unknown reports/subreports
- Known/ignored handling for TSIP report IDs `0x05`, `0x18`, `0x67`, `8F-A7`, and `8F-B1`
- Satellite-count extraction from TSIP `0x6D` packet length
- Validation of `0x46` health byte values before mapping into `GPSHealth`

If the archived local Thunderbolt copy is removed, what is lost is historical reference material only:
- local patch archaeology
- local handoff notes
- bundled TSIP reference PDF

No active firmware feature should depend on keeping the local Thunderbolt source tree in the repo.
