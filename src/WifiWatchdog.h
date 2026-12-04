#pragma once

#include <Arduino.h>

// Wi-Fi supervision and task watchdog for the GPSDO NTP firmware.
// In setup(), after Wi-Fi is started, call WifiWatchdog.begin(...).
// In loop(), call WifiWatchdog.service() once per iteration.
class CWifiWatchdog
{
public:
  // pfnOnRecovered is invoked after the STA link comes back, so the sketch
  // can close and re-open the NTP UDP listener and related network services.
  void begin(void (*pfnOnRecovered)() = nullptr);
  void service();

private:
  static constexpr uint32_t _u32CheckIntervalMs = 30000;
  static constexpr uint32_t _u32RestartAfterMs = 120000;
  static constexpr uint32_t _u32WdtTimeoutS = 15;

  uint32_t _u32LastReconnectMs = 0;
  uint32_t _u32DownSinceMs = 0;
  bool _bDown = false;
  bool _bBegan = false;
  void (*_pfnOnRecovered)() = nullptr;

  bool bLinkHealthy() const;
  void startTaskWdt();
  void feedTaskWdt();
  void logResetReason() const;
  void disableWifiSleep() const;
};

extern CWifiWatchdog WifiWatchdog;
