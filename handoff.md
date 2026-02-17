# Handoff

## Recent prompts / objectives
- 2026-01-21: Review GPS-DO repo, make PlatformIO build/libdeps paths OS-aware, move secrets.h into include/, create handoff.md.
- 2026-01-24: Investigate ESP32 reboot loop with no Thunderbolt connected; prevent assert reset.
- 2026-01-24: Avoid calling `setPacketBroadcastMask` when no GPS serial data is detected; revert library assert change.
- 2026-01-24: VFD-only test firmware; isolate display issues, add reset handling, consider test mode.
- 2026-01-26: Restore full firmware and add mock Thunderbolt data for display bring-up.
- 2026-01-26: Defer Thunderbolt broadcast-mask command until after boot to avoid hang when serial is connected.
- 2026-01-26: Added direct TSIP broadcast-mask sender (no wait-for-ack) gated on RX activity.
- 2026-01-26: Added ArduinoOTA support after WiFi connects.
- 2026-01-26: Show IP address for 2 seconds after WiFi connect (for DHCP visibility).
- 2026-01-26: Show WiFi hostname on VFD and serial after connect (for DHCP/mDNS troubleshooting).
- 2026-01-26: Lowered Serial baud to 9600 for long USB cable stability.
- 2026-01-26: Updated VFD layout to show scrolling date on line 1 and seconds indicator on line 2.
- 2026-01-27: Switch FutabaSD08FA library to SomerledDesign/FutabaSD08FA (lib_deps) and retire local lib override.
- 2026-01-27: Add periodic Thunderbolt status log over Serial to help diagnose no-sats condition.
- 2026-01-27: Implement ArduinoLog for key Serial output with 1s status interval.
- 2026-01-27: Add TSIP packet counters (8F-AB/8F-AC/0x46/0x6D) to diagnose missing status updates.
- 2026-01-27: Revert TSIP packet logger due to heap corruption; add safe parsed-packet counter instead.
- 2026-01-27: Set TSIP broadcast mask to PBM_DEFAULT and send one-shot 8E-AC request after RX activity.
- 2026-01-27: Add Thunderbolt internal report counters for 8F-AB/8F-AC/0x46/0x6D.
- 2026-01-27: Parse 0x6D satellite count in fork; add one-shot health request (TSIP 0x26 assumed).
- 2026-01-27: Adjust 0x6D parsing to read SV count from payload byte 2.
- 2026-01-27: Correct 0x6D parsing: derive SV count from payload length (len - 16).
- 2026-01-27: Retry health (0x26) request every 60s until 0x46 received.
- 2026-01-27: Hide NTP status until GPS time/date is valid; reply unsynchronized if time invalid.
- 2026-01-27: Add GPS week rollover correction using week_no/time_of_week to fix date.
- 2026-01-27: Gate NTP display/response on health==DOING_FIXES (time accuracy per 0x46).
- 2026-01-27: Add non-blocking 0x1F software version request every 12s to test TX.
- 2026-01-27: Add report counter for 0x45 (software version) to confirm TX responses.
- 2026-01-27: Add periodic 0x24 GPS selection list request to trigger 0x46/0x4B reports.
- 2026-01-27: Use library-framed 0x26 health request and track 0x4B addl status reports.
- 2026-01-28: Increase 0x26 health request cadence to every 12 seconds.
- 2026-01-27: Move local Thunderbolt library to `extra/Thunderbolt_local_backup` and switch `lib_deps` to the fork.
- 2026-01-28: Log unknown report codes and 8F subreports to debug missing 0x46/0x4B.
- 2026-01-28: Remove 0x25/0x26 requests and health diagnostic loop; rely on rcvr_status fallback.
- 2026-01-28: Add raw TSIP byte logging (16 bytes/line) before decode via library callback.
- 2026-01-28: Treat 8F-A7 subreport as known; improve unknown-report log formatting.
- 2026-01-28: Derive health from receiver status when 0x46 missing to drive UI/locking.
- 2026-01-28: Re-introduce 0x25 (addl status) request and schedule 0x26 (health) every minute after initial request.
- 2026-01-28: Treat report codes 0x18 and 0x67 as known in Thunderbolt fork to reduce unknown spam.
- 2026-02-17: Validate 0x46 health values in Thunderbolt parser and map invalid values to HLTH_UNKNOWN.
- 2026-02-17: Treat TSIP report 0x05 and superpacket subreport 8F-B1 as known/ignored.
- 2026-02-17: Rate-limit TBOLT unknown-report logs unless counters change.
- 2026-02-17: User declared Milestones 1, 2, and 3 complete.

## Recent commits (last 3)
- fixed reboot issue.  working version .6
- push all the important stuff
- created secrets.h.example

## Completed milestones
- Config adjusted for OS-aware PlatformIO cache paths (via `pio_paths.py`).
- Secrets header moved to `include/` and docs updated.
- PlatformIO scripts stored in `scripts/` (e.g., `scripts/pio_paths.py`).
- Prevented reboot loop when Thunderbolt is disconnected by skipping `setPacketBroadcastMask` if no serial data is detected.
- Restored full GPSDO firmware and added `MOCK_THUNDERBOLT` dummy time/status feed for display testing.
- Deferred Thunderbolt packet broadcast mask setup to post-boot (after 5s) to avoid lockup with serial connected.
- Added direct TSIP mask send (0x8E A5) once RX bytes are seen to request timing packets without blocking.
- Enabled OTA updates via `ArduinoOTA` (initialized after WiFi/UDP ready).
- Show IP address on VFD for 2 seconds after WiFi connects.
- Show WiFi hostname on VFD/serial after WiFi connects.
- Serial monitor baud set to 9600 in both environments.
- VFD status line now shows time left and a 10-char scrolling date window on the right; line 2 shows status + seconds indicator at last char when locked.
- FutabaSD08FA now pulled via `lib_deps` (local lib backup moved out of `lib/`).
- Added 5s Thunderbolt status log (sats/health/receiver mode/alarms) to Serial.
- Switched Thunderbolt status and WiFi logs to ArduinoLog (1s interval).
- Added TSIP packet counters and last-seen timestamps to Serial log.
- Replaced TSIP packet logger with `gotPacket` counter and last-seen timestamp log.
- Broadcast mask now uses PBM_DEFAULT; added direct request for supplemental timing packet.
- Thunderbolt library now tracks report counts/timestamps; main logs them.
- Fork updated to parse 0x6D satellite count; GPS-DO sends a direct health request after RX.
- Fork updated: SV count now read via getPacketByte(2).
- Fork updated: 0x6D SV count from payload length.
- Health request now repeats periodically until a 0x46 report is seen.
- NTP display gated on valid time; NTP replies unsync when time invalid.
- Date/time now corrected using GPS week rollover (add 1024 weeks until year >= 2015).
- NTP now requires health==DOING_FIXES; otherwise replies unsync and shows WIFI.
- Thunderbolt fork now exposes requestSoftwareVersion(); GPS-DO sends it every 12s.
- Thunderbolt report stats now include 0x45; GPS-DO logs it.
- GPS-DO now requests GPS selection list every 30s to provoke health reports.
- Thunderbolt fork now exposes requestHealth(); report stats include 0x4B and GPS-DO logs it.
- Health request now retried every 12 seconds (while health report absent).
- Local Thunderbolt copy archived with notes; project now pulls `SomerledDesign/Thunderbolt` via `lib_deps`.
- Thunderbolt fork now tracks unknown report codes and 8F subreports; GPS-DO logs them.
- GPS-DO no longer sends 0x25/0x26; health display uses rcvr_status fallback.
- Thunderbolt fork now exposes raw-byte callback; GPS-DO logs raw serial bytes.
- Thunderbolt fork now treats 8F-A7 as known; GPS-DO logs unknown codes in hex safely.
- GPS-DO now falls back to rcvr_status for health display/accuracy when 0x46 absent.
- Thunderbolt fork now treats 0x18 and 0x67 reports as known to reduce 'unknown' spam.
- GPS-DO now requests 0x25 once after RX and 0x26 every 60s after that.
- Thunderbolt fork now validates 0x46 health byte and rejects invalid values as HLTH_UNKNOWN.
- Thunderbolt fork now treats 0x05 and 8F-B1 as known to cut unknown-report noise.
- GPS-DO now logs `TBOLT unk` only on change (or every 60s).
- Milestones 1, 2, and 3 are now treated as complete per user confirmation.

## Open questions
- Confirm Windows cache path location is correct (`%USERPROFILE%\AppData\Local\PlatformIO\GPSDO\...`).
- Should VFD reset be driven via IO18 high-side circuit (active-HIGH reset)? User observed reset blanks display when tied to +5V.
- Should we enter VFD test mode (sequence 01 02 05 03 00) at boot to observe output?
- Thunderbolt warm-up/self-survey can take 15–60+ minutes before GPS lock and valid date/time; allow extended run time.

## Known limitations / TODOs
- NTP stratum/leap indicator not tied to lock state (always stratum 1).
- No long-term holdover calibration; RTC drifts when GPS is lost.
- VFD and UART pin mappings are hard-coded in `src/main.cpp`.
- VFD test firmware: add library `softReset()` method, use IO18 hardware reset (active-HIGH pulse >= 2 ms), and optional test mode sequence.
