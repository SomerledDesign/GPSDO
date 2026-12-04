#include "WifiWatchdog.h"

#include <WiFi.h>
#include <esp_system.h>
#include <esp_task_wdt.h>
#include <ArduinoLog.h>

CWifiWatchdog WifiWatchdog;

bool CWifiWatchdog::bLinkHealthy() const
{
  if (WiFi.status() != WL_CONNECTED)
  {
    return false;
  }
  if (static_cast<uint32_t>(WiFi.localIP()) == 0)
  {
    return false;
  }
  if (static_cast<uint32_t>(WiFi.gatewayIP()) == 0)
  {
    return false;
  }
  return true;
}

void CWifiWatchdog::disableWifiSleep() const
{
  WiFi.setSleep(false);
}

void CWifiWatchdog::logResetReason() const
{
  const esp_reset_reason_t eReason = esp_reset_reason();
  const char *pReason = "other";
  switch (eReason)
  {
  case ESP_RST_POWERON:
    pReason = "power-on";
    break;
  case ESP_RST_EXT:
    pReason = "external";
    break;
  case ESP_RST_SW:
    pReason = "software";
    break;
  case ESP_RST_PANIC:
    pReason = "panic";
    break;
  case ESP_RST_INT_WDT:
    pReason = "int-wdt";
    break;
  case ESP_RST_TASK_WDT:
    pReason = "task-wdt";
    break;
  case ESP_RST_WDT:
    pReason = "wdt";
    break;
  case ESP_RST_DEEPSLEEP:
    pReason = "deepsleep";
    break;
  case ESP_RST_BROWNOUT:
    pReason = "brownout";
    break;
  case ESP_RST_SDIO:
    pReason = "sdio";
    break;
  default:
    break;
  }
  Log.notice("WifiWatchdog reset reason=%s (%d)\n", pReason, static_cast<int>(eReason));
}

void CWifiWatchdog::startTaskWdt()
{
#if defined(ESP_IDF_VERSION_MAJOR) && (ESP_IDF_VERSION_MAJOR >= 5)
  esp_task_wdt_config_t cfg = {};
  cfg.timeout_ms = _u32WdtTimeoutS * 1000U;
  cfg.idle_core_mask = 0;
  cfg.trigger_panic = true;
  if (esp_task_wdt_reconfigure(&cfg) != ESP_OK)
  {
    esp_task_wdt_init(&cfg);
  }
#else
  esp_task_wdt_init(_u32WdtTimeoutS, true);
#endif
  esp_task_wdt_add(nullptr);
}

void CWifiWatchdog::feedTaskWdt()
{
  esp_task_wdt_reset();
}

void CWifiWatchdog::begin(void (*pfnOnRecovered)())
{
  _pfnOnRecovered = pfnOnRecovered;
  _bBegan = true;
  _bDown = !bLinkHealthy();
  _u32DownSinceMs = _bDown ? millis() : 0;
  _u32LastReconnectMs = millis();

  logResetReason();
  disableWifiSleep();
  startTaskWdt();
  Log.notice("WifiWatchdog started sleep=off check=%lus restart=%lus wdt=%lus\n",
             static_cast<unsigned long>(_u32CheckIntervalMs / 1000UL),
             static_cast<unsigned long>(_u32RestartAfterMs / 1000UL),
             static_cast<unsigned long>(_u32WdtTimeoutS));
}

void CWifiWatchdog::service()
{
  if (!_bBegan)
  {
    return;
  }

  feedTaskWdt();

  const bool bHealthy = bLinkHealthy();
  if (bHealthy)
  {
    if (_bDown)
    {
      _bDown = false;
      _u32DownSinceMs = 0;
      disableWifiSleep();
      Log.notice("WifiWatchdog link recovered ip=%d.%d.%d.%d\n",
                 WiFi.localIP()[0], WiFi.localIP()[1], WiFi.localIP()[2], WiFi.localIP()[3]);
      if (_pfnOnRecovered != nullptr)
      {
        _pfnOnRecovered();
      }
    }
    return;
  }

  const uint32_t u32NowMs = millis();
  if (!_bDown)
  {
    _bDown = true;
    _u32DownSinceMs = u32NowMs;
    Log.warning("WifiWatchdog link lost, will reconnect and restart after %lus\n",
                static_cast<unsigned long>(_u32RestartAfterMs / 1000UL));
  }

  if ((u32NowMs - _u32LastReconnectMs) >= _u32CheckIntervalMs)
  {
    _u32LastReconnectMs = u32NowMs;
    Log.warning("WifiWatchdog reconnect attempt\n");
    WiFi.reconnect();
    disableWifiSleep();
  }

  if ((u32NowMs - _u32DownSinceMs) >= _u32RestartAfterMs)
  {
    Log.error("WifiWatchdog link down for %lus, restarting\n",
              static_cast<unsigned long>(_u32RestartAfterMs / 1000UL));
    delay(50);
    ESP.restart();
  }
}
