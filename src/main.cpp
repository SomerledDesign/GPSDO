// Pinout wiring MH-ET Live D1 Minikit
//  Notes: Pin/Function/Physical Pin Number | Physical Pin Number, Function/Pin
//           o  normal pin
//          (o) Pin is in white silkscreen
//          ~   PWM/I2C/1 Wire Pin,
//          x = Pin is being used.
//
//                                               /------------------------------------------------\
//                                              /  Wemos D1 mini32 (top view, USB at bottom)       \
//                                             /                                                    \
//                 GND  1|2   RST              |  GND o  | (o)  RST               IO1  (o) |  o GND  |        TXD:0  21|22 GND
//                 N/C   |   SVP/ADC           |  N/C o  | (o)  A0                IO3  (o) |  x IO27 |        RXD:0    |24 ===VFD D4===
//     ADC3/SVN/GPIO39   |6  ===VFD D3===      | IO39 o  | (x)  IO26              IO22~(o) |  x IO25 |        D1/SCL   |26 ===VFD D2===
//         ADC1/GPIO35   |   D5/GPIO18/ SCK:0  | IO35 o  | (o)  IO18              IO21~(o) |  x IO32 |        D2/SDA   |28 ===VFD D0===
//       ===VFD D1===   9|   D6/GPIO19/MISO:0  | IO33 x  | (o)  IO19              IO17 (x) |  x IO12 |  TBOLT_TX_PIN 29|30 ===VFD D6===
//         ADC0/GPIO34   |   D7/GPIO23/MOSI:0  | IO34 o  | (o)  IO23              IO16 (x) |  x~IO4  |  TBOLT_RX_PIN 31|32 ===VFD WS===
//       ===VFD D5===  13|   D8/GPIO5 /  CS:0  | IO14 x  | (o)  IO5               GND  (o) |  o~IO0  |           GND   |   PWM0:1
//                 N/C   |   3v3               |  N/C o  | (o)  3v3               Vcc  (o) |  o~IO2  |           VCC   |   PWM0:0
//     TXD:1/SD2/GPIO9   |18 ===VFD D7===      | IO9  o  |  X   IO13              IO15  o  |  o IO8  |           TD0   |   CLK
//          CMD/GPIO11 19|20 GPIO10/SD3/RXD:1  | IO11 o  |  O   IO10              IO7   o  |  o IO6  |           SD0 39|40 SD1
//                                             |                                                     |
//                                             |_                                                    |
//                                               |_                                                  |
//                                              O--| RST               | USB |                       |
//                                               |-                    |     |                       |
//                                               +--------------------^+-----+^----------------------+
// Update these pins to match your wiring.
//
// Splash screen storyboard (20x2 VFD):
//
//   +--------------------+
//   |GPSDO TB v0.6.9     |
//   |Booting...          |   3 seconds
//   +--------------------+
//             | 
//   +--------------------+
//   |GPSDO TB v0.6.9     |
//   |WiFi connect...     |   3 seconds
//   +--------------------+
//             |
//   +--------------------+
//   |GPSDO TB v0.6.9     |
//   |WiFi OK             |   3 seconds
//   +--------------------+
//             |
//   +--------------------+
//   |ntp 10.72.72.86     |
//   |08:37:12 UTC        |   3 seconds
//   +--------------------+
//             |
//   +--------------------+
//   |GPSDO TB v0.6.9     |
//   |WiFi failed         |   3 seconds
//   +--------------------+

#include <Arduino.h>
#include <WiFi.h>
#include <AsyncUDP.h>
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <WebServer.h>
#include <lwip/def.h>
#include <TimeLib.h>
#include <ArduinoLog.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <ctype.h>

#include "secrets.h"
#include "WifiWatchdog.h"
#include "FutabaSD08FA.h"

#ifndef MOCK_THUNDERBOLT
#define MOCK_THUNDERBOLT 0
#endif

#ifndef TBOLT_CONFIGURE_ON_BOOT
#define TBOLT_CONFIGURE_ON_BOOT 0
#endif

#ifndef TBOLT_DIRECT_MASK
#define TBOLT_DIRECT_MASK 1
#endif

#if MOCK_THUNDERBOLT
#include "gpstype.h"

class RTCFallBack
{
public:
  virtual const uint32_t getUnixTime() = 0;
  virtual void setTime(time_t unixTime)
  {
    (void)unixTime;
  }
  virtual uint32_t getSyncInterval()
  {
    return 60;
  }
};

class Thunderbolt
{
public:
  explicit Thunderbolt(Stream &serial) : _serial(&serial) {}

  bool readSerial()
  {
    updateFakeData();
    return true;
  }

  void registerFallback(RTCFallBack &fallback) { _fallBack = &fallback; }
  bool processFallback() { return false; }

  bool setPacketBroadcastMask(uint8_t mask)
  {
    (void)mask;
    return true;
  }

  const GPSStatus &getStatus() const { return _status; }
  const GPSTime &getGPSTime() const { return _time; }

  time_t getUnixTime()
  {
    updateFakeData();
    return _unixTime;
  }

  void now(uint32_t *secs, uint32_t *fract)
  {
    updateFakeData();
    *secs = _ntpSeconds;
    *fract = 0;
  }

private:
  void updateFakeData()
  {
    const uint32_t nowSec = millis() / 1000;
    if (nowSec == _lastSecond)
    {
      return;
    }
    _lastSecond = nowSec;
    _unixTime = kBaseUnix + nowSec;
    _ntpSeconds = _unixTime + kUnixToNtp;

    tm timeInfo{};
    gmtime_r(&_unixTime, &timeInfo);

    _time.Second = static_cast<uint8_t>(timeInfo.tm_sec);
    _time.Minute = static_cast<uint8_t>(timeInfo.tm_min);
    _time.Hour = static_cast<uint8_t>(timeInfo.tm_hour);
    _time.Day = static_cast<uint8_t>(timeInfo.tm_mday);
    _time.Month = static_cast<uint8_t>(timeInfo.tm_mon + 1);
    _time.Year = static_cast<uint16_t>(timeInfo.tm_year + 1900);
    _time.utc_offs = 0;
    _time.timing_flags = UTC_TIME;
    _time.time_of_week = 0;
    _time.week_no = 0;

    _status.health = HLTH_DOING_FIXES;
    _status.n_satellites = 8 + (nowSec % 5);
    _status.critical_alarms = 0;
    _status.minor_alarms = 0;
    _status.rcvr_status = DoingFixes;
    _status.disc_mode = Normal;
    _status.disc_activity = Inactive;
  }

  static constexpr time_t kBaseUnix = 1767225600;    // 2026-01-01 00:00:00 UTC
  static constexpr uint32_t kUnixToNtp = 2208988800; // seconds between 1900 and 1970

  Stream *_serial = nullptr;
  RTCFallBack *_fallBack = nullptr;
  GPSStatus _status{};
  GPSTime _time{};
  time_t _unixTime = 0;
  uint32_t _ntpSeconds = 0;
  uint32_t _lastSecond = 0;
};
#else
#include "Thunderbolt.h"
#endif

// --------------------------------------------------------------------------------------
// User configuration (adjust to match your wiring and network)
// --------------------------------------------------------------------------------------
constexpr const char *WIFI_SSID = ssid;
constexpr const char *WIFI_PASS = password;
constexpr const char *WIFI_HOSTNAME = wifi_hostname;
constexpr const char *HAM_CALLSIGN = station_callsign;
constexpr const char *HAM_ARRL_SECTION = arrl_section;
constexpr const char *HAM_COUNTY = station_county;
constexpr const char *HAM_CQ_ZONE = cq_zone;
constexpr const char *HAM_ITU_ZONE = itu_zone;
constexpr const char *HAM_STATE = state;
constexpr const char *HAM_COUNTRY = country;
constexpr const char *HAM_DXCC = dxcc;
constexpr char SOFTWARE_VERSION[] = "0.6.9";

// Thunderbolt TSIP UART on ESP32 (use any free HW serial pins on the devkit)
constexpr int TBOLT_RX_PIN = 16; // Thunderbolt TX -> ESP32 RX
constexpr int TBOLT_TX_PIN = 17; // Thunderbolt RX -> ESP32 TX
#if MOCK_THUNDERBOLT
constexpr uint32_t TBOLT_BAUD = 9600;
#else
constexpr uint32_t TBOLT_BAUD = TSIP_BAUD_RATE;
#endif

// Futaba NA202SD08FA parallel interface pins (20x2 VFD)
// Update these to the GPIOs you actually wire.
constexpr uint8_t VFD_STROBE = 4; // [IO4]
constexpr uint8_t VFD_D0 = 32;    // [IO32]
constexpr uint8_t VFD_D1 = 33;    // [IO33]
constexpr uint8_t VFD_D2 = 25;    // [IO25]
constexpr uint8_t VFD_D3 = 26;    // [IO26]
constexpr uint8_t VFD_D4 = 27;    // [IO27]
constexpr uint8_t VFD_D5 = 14;    // [IO14]
constexpr uint8_t VFD_D6 = 12;    // [IO12]
constexpr uint8_t VFD_D7 = 13;    // [IO13]

constexpr uint8_t DISPLAY_COLUMNS = 20;
constexpr uint8_t DISPLAY_ROWS = 2;
constexpr uint32_t DISPLAY_INTERVAL_MS = 500;
constexpr uint32_t RTC_SYNC_INTERVAL_MS = 1000;
constexpr uint32_t STATUS_HOLD_MS = 10000;
constexpr uint32_t SLEEP_SWAP_MS = 30000;
constexpr uint32_t SLEEP_IP_INTERVAL_MS = 120000;
constexpr uint32_t SLEEP_IP_DURATION_MS = 14500;
constexpr uint32_t TBOLT_DETECT_TIMEOUT_MS = 1500;
constexpr uint32_t DATE_SCROLL_INTERVAL_MS = 450;
constexpr bool DATE_FORMAT_MDY = false;
constexpr bool CLOCK_UPDATE_WINDOW_ENABLED = true;
constexpr int16_t TIMEZONE_OFFSET_MINUTES = 0; // local = UTC + offset
constexpr bool DST_ACTIVE = false;
constexpr uint16_t CLOCK_UPDATE_START_MINUTES = 120; // 02:00 local
constexpr uint16_t CLOCK_UPDATE_WINDOW_MINUTES = 30; // 30 minutes
constexpr uint32_t GPS_EPOCH_UNIX = 315964800;       // 1980-01-06 00:00:00 UTC
constexpr uint32_t SECONDS_PER_WEEK = 604800;
constexpr uint32_t GPS_ROLLOVER_WEEKS = 1024;
constexpr uint32_t GPS_ROLLOVER_SECONDS = GPS_ROLLOVER_WEEKS * SECONDS_PER_WEEK;
constexpr uint32_t TBOLT_STATUS_LOG_INTERVAL_MS = 1000;
constexpr uint32_t STATUS_PAGE_SWAP_MS = 10000;
constexpr uint8_t STATUS_PAGE_COUNT = 4;

HardwareSerial thunderboltSerial(1);
Thunderbolt thunderbolt(thunderboltSerial);
FutabaSD08FA vfd(VFD_STROBE, VFD_D0, VFD_D1, VFD_D2, VFD_D3, VFD_D4, VFD_D5, VFD_D6, VFD_D7);
AsyncUDP ntpUdp;
WebServer webServer(80);

static uint8_t rawLogBuf[16] = {0};
static uint8_t rawLogCount = 0;
static uint32_t rawLogOffset = 0;
static char serialCommandBuffer[64] = {0};
static size_t serialCommandLength = 0;
String lastCommandResult = "none";
enum class SerialLiveMode : uint8_t
{
  Quiet = 0,
  Info,
  Log
};

SerialLiveMode serialLiveMode = SerialLiveMode::Quiet;
bool rawByteLoggingEnabled = false;
bool wifiRefreshPending = false;
bool wifiRefreshInProgress = false;
bool webServerStarted = false;

time_t correctedUnixTime(const GPSTime &t, bool *validOut);
const char *healthToShortString(GPSHealth h);
const char *netStatusLabel();
GPSHealth deriveHealth(const GPSStatus &s);
void refreshWifiConnection();
void startServices();
void restartNetworkServices();
extern bool wifiReady;
extern bool tboltAdditionalRequested;
extern uint32_t tboltLastHealthReqMs;
extern uint32_t tboltLastVersionReqMs;
extern uint32_t tboltLastSelectionReqMs;
extern uint32_t tboltPacketCount;

void formatLogTimestamp(char *out, size_t outSize) {
  struct tm timeinfo;
  unsigned long ms = millis();
  unsigned long msPart = ms % 1000UL;
  if (getLocalTime(&timeinfo, 0)) {
    strftime(out, outSize, "%Y%m%d:%H:%M:%S", &timeinfo);
    return;
  }
  unsigned long totalSeconds = ms / 1000UL;
  unsigned long seconds = totalSeconds % 60UL;
  unsigned long minutes = (totalSeconds / 60UL) % 60UL;
  unsigned long hours = (totalSeconds / 3600UL) % 24UL;
  snprintf(out, outSize, "%02lu:%02lu:%02lu.%03lu", hours, minutes, seconds, msPart);
}

void logRawLine(const uint8_t *bytes, uint8_t count, uint32_t offset) {
  char ts[24] = {0};
  formatLogTimestamp(ts, sizeof(ts));
  Serial.printf("[%s] 0x%04lX:", ts, static_cast<unsigned long>(offset));
  for (uint8_t i = 0; i < count; i++) {
    Serial.printf(" 0x%02X", bytes[i]);
  }
  Serial.print("\r\n");
}

String trimmedLowerCommand(const String &input)
{
  String command = input;
  command.trim();
  command.toLowerCase();
  return command;
}

String buildStatusSummary()
{
  const GPSStatus &s = thunderbolt.getStatus();
  const GPSTime &t = thunderbolt.getGPSTime();
  bool timeValid = false;
  const time_t unixTime = correctedUnixTime(t, &timeValid);
  const GPSHealth health = deriveHealth(s);
  tm timeInfo{};
  char timeText[32] = "--:--:-- UTC";
  char dateText[32] = "--/--/----";
  if (timeValid && gmtime_r(&unixTime, &timeInfo) != nullptr)
  {
    strftime(timeText, sizeof(timeText), "%H:%M:%S UTC", &timeInfo);
    strftime(dateText, sizeof(dateText), "%m/%d/%Y", &timeInfo);
  }

  char summary[192] = {0};
  snprintf(summary, sizeof(summary),
           "time=%s date=%s health=%s net=%s sats=%d alarms=%u/%u parsed=%lu",
           timeText,
           dateText,
           healthToShortString(health),
           netStatusLabel(),
           s.n_satellites,
           s.critical_alarms,
           s.minor_alarms,
           static_cast<unsigned long>(tboltPacketCount));
  return String(summary);
}

void printCommandHelp(Print &out)
{
  out.println("+--------------------------------------------------------------+");
  out.println("|                  GPSDO COMMAND CONSOLE 0.6.9                 |");
  out.println("+--------------------------------------------------------------+");
  out.println("|  SERIAL USE: TYPE COMMAND, THEN PRESS <CR> / ENTER           |");
  out.println("|  WEB USE:    CLICK THE MATCHING BUTTON                       |");
  out.println("+--------------------------------------------------------------+");
  out.println("|  SYSTEM                                                      |");
  out.println("|    HELP    - show this menu                                  |");
  out.println("|    REBOOT  - restart the ESP32                               |");
  out.println("|                                                              |");
  out.println("|  LIVE SERIAL                                                 |");
  out.println("|    Q       - quiet mode                                      |");
  out.println("|    I       - toggle compact live info                        |");
  out.println("|    L       - toggle detailed live log                        |");
  out.println("|                                                              |");
  out.println("|  STATUS                                                      |");
  out.println("|    STATUS  - summary of time, health, net, sats              |");
  out.println("|    TIME    - current UTC time/date validity                  |");
  out.println("|    WIFI    - hostname and IP                                 |");
  out.println("|    REFRSH  - reconnect and renew DHCP lease                  |");
  out.println("|    TBOLT   - Thunderbolt status summary                      |");
  out.println("|                                                              |");
  out.println("|  THUNDERBOLT REQUESTS                                        |");
  out.println("|    REQ25   - additional status                               |");
  out.println("|    REQ26   - health                                          |");
  out.println("|    REQ1F   - software version                                |");
  out.println("|    REQ24   - GPS selection list                              |");
  out.println("+--------------------------------------------------------------+");
}

void printCommandHelpUTF(Print &out)
{
  out.println("┌──────────────────────────────────────────────────────────────┐");
  out.println("│                  GPSDO COMMAND CONSOLE 0.6.9                 │");
  out.println("├──────────────────────────────────────────────────────────────┤");
  out.println("│  SERIAL USE: TYPE COMMAND, THEN PRESS <CR> / ENTER           │");
  out.println("│  WEB USE:    CLICK THE MATCHING BUTTON                       │");
  out.println("├──────────────────────────────────────────────────────────────┤");
  out.println("│  SYSTEM                                                      │");
  out.println("│    ?       - show this UTF menu                              │");
  out.println("│    HELP    - show ASCII menu                                 │");
  out.println("│    REBOOT  - restart the ESP32                               │");
  out.println("│                                                              │");
  out.println("│  LIVE SERIAL                                                 │");
  out.println("│    Q       - quiet mode                                      │");
  out.println("│    I       - toggle compact live info                        │");
  out.println("│    L       - toggle detailed live log                        │");
  out.println("│                                                              │");
  out.println("│  STATUS                                                      │");
  out.println("│    STATUS  - summary of time, health, net, sats              │");
  out.println("│    TIME    - current UTC time/date validity                  │");
  out.println("│    WIFI    - hostname and IP                                 │");
  out.println("│    REFRSH  - reconnect and renew DHCP lease                  │");
  out.println("│    TBOLT   - Thunderbolt status summary                      │");
  out.println("│                                                              │");
  out.println("│  THUNDERBOLT REQUESTS                                        │");
  out.println("│    REQ25   - additional status                               │");
  out.println("│    REQ26   - health                                          │");
  out.println("│    REQ1F   - software version                                │");
  out.println("│    REQ24   - GPS selection list                              │");
  out.println("└──────────────────────────────────────────────────────────────┘");
}

String runCommand(const String &rawCommand, Print *serialOut = nullptr)
{
  const String command = trimmedLowerCommand(rawCommand);
  const GPSStatus &s = thunderbolt.getStatus();

  if (command.isEmpty() || command == "help")
  {
    if (serialOut != nullptr)
    {
      printCommandHelp(*serialOut);
    }
    lastCommandResult = "help listed";
    return lastCommandResult;
  }

  if (command == "?")
  {
    if (serialOut != nullptr)
    {
      printCommandHelpUTF(*serialOut);
    }
    lastCommandResult = "utf help listed";
    return lastCommandResult;
  }

  if (command == "status")
  {
    lastCommandResult = buildStatusSummary();
  }
  else if (command == "q" || command == "quiet")
  {
    serialLiveMode = SerialLiveMode::Quiet;
    rawByteLoggingEnabled = false;
    lastCommandResult = "serial live output quiet";
  }
  else if (command == "i" || command == "info")
  {
    const bool disabling = serialLiveMode == SerialLiveMode::Info;
    serialLiveMode = disabling ? SerialLiveMode::Quiet : SerialLiveMode::Info;
    rawByteLoggingEnabled = false;
    lastCommandResult = disabling ? "serial live info disabled" : "serial live info enabled";
  }
  else if (command == "l" || command == "log")
  {
    const bool disabling = serialLiveMode == SerialLiveMode::Log;
    serialLiveMode = disabling ? SerialLiveMode::Quiet : SerialLiveMode::Log;
    rawByteLoggingEnabled = false;
    lastCommandResult = disabling ? "serial live log disabled" : "serial live log enabled";
  }
  else if (command == "time")
  {
    const GPSTime &t = thunderbolt.getGPSTime();
    bool timeValid = false;
    const time_t unixTime = correctedUnixTime(t, &timeValid);
    tm timeInfo{};
    char buffer[96] = {0};
    if (timeValid && gmtime_r(&unixTime, &timeInfo) != nullptr)
    {
      strftime(buffer, sizeof(buffer), "time %H:%M:%S UTC date %m/%d/%Y valid=yes", &timeInfo);
    }
    else
    {
      snprintf(buffer, sizeof(buffer), "time unavailable valid=no");
    }
    lastCommandResult = buffer;
  }
  else if (command == "wifi")
  {
    const char *hostname = WiFi.getHostname();
    if (hostname == nullptr || hostname[0] == '\0')
    {
      hostname = "unknown";
    }
    lastCommandResult = "wifi host=" + String(hostname) + " mac=" + WiFi.macAddress() + " ip=" + WiFi.localIP().toString() + " state=" + (wifiReady ? "connected" : "down");
  }
  else if (command == "refrsh" || command == "refreshwifi" || command == "wifi-refresh" || command == "renewwifi")
  {
    wifiRefreshPending = true;
    lastCommandResult = "WiFi refresh queued (DHCP)";
  }
  else if (command == "tbolt")
  {
    char buffer[160] = {0};
    snprintf(buffer, sizeof(buffer),
             "tbolt sats=%d health=%s rcvr=%d disc=%d act=%d alarms=%u/%u",
             s.n_satellites,
             healthToShortString(deriveHealth(s)),
             static_cast<int>(s.rcvr_status),
             static_cast<int>(s.disc_mode),
             static_cast<int>(s.disc_activity),
             s.critical_alarms,
             s.minor_alarms);
    lastCommandResult = buffer;
  }
  else if (command == "req25")
  {
#if !MOCK_THUNDERBOLT
    thunderbolt.requestAdditionalStatus();
    tboltAdditionalRequested = true;
    tboltLastHealthReqMs = millis();
    lastCommandResult = "sent Thunderbolt request 0x25 additional status";
#else
    lastCommandResult = "mock mode: req25 unavailable";
#endif
  }
  else if (command == "req26")
  {
#if !MOCK_THUNDERBOLT
    thunderbolt.requestHealth();
    tboltLastHealthReqMs = millis();
    lastCommandResult = "sent Thunderbolt request 0x26 health";
#else
    lastCommandResult = "mock mode: req26 unavailable";
#endif
  }
  else if (command == "req1f")
  {
#if !MOCK_THUNDERBOLT
    thunderbolt.requestSoftwareVersion();
    tboltLastVersionReqMs = millis();
    lastCommandResult = "sent Thunderbolt request 0x1F software version";
#else
    lastCommandResult = "mock mode: req1f unavailable";
#endif
  }
  else if (command == "req24")
  {
#if !MOCK_THUNDERBOLT
    thunderbolt.requestGpsSelectionList();
    tboltLastSelectionReqMs = millis();
    lastCommandResult = "sent Thunderbolt request 0x24 GPS selection list";
#else
    lastCommandResult = "mock mode: req24 unavailable";
#endif
  }
  else if (command == "reboot")
  {
    lastCommandResult = "rebooting";
    if (serialOut != nullptr)
    {
      serialOut->println(lastCommandResult);
      serialOut->flush();
    }
    ESP.restart();
  }
  else
  {
    lastCommandResult = "unknown command: " + command;
    if (serialOut != nullptr)
    {
      serialOut->println(lastCommandResult);
      serialOut->println("Type `help` for the command list.");
    }
    return lastCommandResult;
  }

  if (serialOut != nullptr)
  {
    serialOut->println(lastCommandResult);
  }
  return lastCommandResult;
}

void processSerialCommands()
{
  while (Serial.available() > 0)
  {
    const int value = Serial.read();
    if (value < 0)
    {
      break;
    }

    const char c = static_cast<char>(value);
    if (c == '\r' || c == '\n')
    {
      if (serialCommandLength > 0)
      {
        serialCommandBuffer[serialCommandLength] = '\0';
        runCommand(String(serialCommandBuffer), &Serial);
        serialCommandLength = 0;
        serialCommandBuffer[0] = '\0';
      }
      continue;
    }

    if (isprint(static_cast<unsigned char>(c)) && serialCommandLength < (sizeof(serialCommandBuffer) - 1))
    {
      serialCommandBuffer[serialCommandLength++] = c;
    }
  }
}

void rawByteCallback(uint8_t byte) {
  if (!rawByteLoggingEnabled)
  {
    return;
  }
  rawLogBuf[rawLogCount++] = byte;
  if (rawLogCount == sizeof(rawLogBuf)) {
    logRawLine(rawLogBuf, rawLogCount, rawLogOffset);
    rawLogOffset += rawLogCount;
    rawLogCount = 0;
  }
}

class EspRtcFallback : public RTCFallBack
{
public:
  const uint32_t getUnixTime() override
  {
    timeval tv{};
    gettimeofday(&tv, nullptr);
    return tv.tv_sec;
  }

  void setTime(time_t unixTime) override
  {
    timeval tv{.tv_sec = unixTime, .tv_usec = 0};
    settimeofday(&tv, nullptr);
    ::setTime(unixTime);
  }

  uint32_t getSyncInterval() override
  {
    return 60;
  }
};

EspRtcFallback rtcFallback;

uint32_t lastDisplayUpdate = 0;
uint32_t lastRtcSync = 0;
bool wifiReady = false;
bool ntpReady = false;
bool otaReady = false;
uint32_t lastStatusChangeMs = 0;
uint32_t lastSleepSwitchMs = 0;
uint32_t lastIpShowMs = 0;
uint32_t ipShowStartMs = 0;
bool inSleepMode = false;
bool ipActive = false;
bool showSleepDate = false;
bool tboltConfigured = false;
bool tboltRxSeen = false;
bool tboltSupplementalRequested = false;
bool tboltAdditionalRequested = false;
uint32_t tboltLastHealthReqMs = 0;
bool tboltTimeValid = false;
bool tboltTimeAccurate = false;
uint32_t tboltLastVersionReqMs = 0;
uint32_t tboltLastSelectionReqMs = 0;
uint16_t dateScrollOffset = 0;
uint32_t lastDateScrollMs = 0;
int16_t dateScrollDir = 1;
uint16_t sleepDateScrollOffset = 0;
uint32_t lastSleepDateScrollMs = 0;
int16_t sleepDateScrollDir = 1;
uint32_t lastTboltStatusLog = 0;
uint32_t tboltPacketCount = 0;
uint32_t tboltLastPacketMs = 0;
bool showLatLonPage = false;
uint8_t statusPageIndex = 0;
uint32_t lastStatusPageSwitchMs = 0;

#if !MOCK_THUNDERBOLT
constexpr uint8_t TBOLT_BROADCAST_MASK = PBM_DEFAULT; // primary + supplemental + sat solutions + ephemeris list
constexpr uint32_t TBOLT_REQ_SUPP_DELAY_MS = 8000;
constexpr uint32_t TBOLT_REQ_HEALTH_DELAY_MS = 12000;
constexpr uint32_t TBOLT_REQ_HEALTH_INTERVAL_MS = 60000;
constexpr uint32_t TBOLT_REQ_VERSION_INTERVAL_MS = 12000;
constexpr uint32_t TBOLT_REQ_SELECTION_INTERVAL_MS = 30000;

void sendTboltBroadcastMaskDirect(uint8_t mask)
{
  constexpr uint8_t TSIP_DLE = 0x10;
  constexpr uint8_t TSIP_ETX = 0x03;
  constexpr uint8_t TSIP_CMD_8E = 0x8E;
  constexpr uint8_t SUBCMD_A5 = 0xA5;

  const uint8_t payload[5] = {SUBCMD_A5, 0x00, mask, 0x00, 0x00};

  thunderboltSerial.write(TSIP_DLE);
  thunderboltSerial.write(TSIP_CMD_8E);
  for (uint8_t byte : payload)
  {
    thunderboltSerial.write(byte);
    if (byte == TSIP_DLE)
    {
      thunderboltSerial.write(byte);
    }
  }
  thunderboltSerial.write(TSIP_DLE);
  thunderboltSerial.write(TSIP_ETX);
}

void sendTboltRequestSupplementalDirect()
{
  constexpr uint8_t TSIP_DLE = 0x10;
  constexpr uint8_t TSIP_ETX = 0x03;
  constexpr uint8_t TSIP_CMD_8E = 0x8E;
  constexpr uint8_t SUBCMD_REQ_SUPP = 0xAC;

  thunderboltSerial.write(TSIP_DLE);
  thunderboltSerial.write(TSIP_CMD_8E);
  thunderboltSerial.write(SUBCMD_REQ_SUPP);
  thunderboltSerial.write(TSIP_DLE);
  thunderboltSerial.write(TSIP_ETX);
}

#endif

struct StatusSnapshot
{
  GPSHealth health = HLTH_UNKNOWN;
  int n_satellites = 0;
  uint16_t critical_alarms = 0;
  uint16_t minor_alarms = 0;
  ReceiverStatus rcvr_status = Unknown;
  DiscipliningMode disc_mode = Normal;
  DiscipliningActivity disc_activity = Inactive;
  bool wifi_ready = false;
  bool ntp_ready = false;
};

StatusSnapshot lastStatusSnapshot;
bool hasStatusSnapshot = false;

// --------------------------------------------------------------------------------------
// Helpers
// --------------------------------------------------------------------------------------

time_t correctedUnixTime(const GPSTime &t, bool *validOut);

bool waitForThunderboltData(uint32_t timeoutMs)
{
  const uint32_t start = millis();
  while (millis() - start < timeoutMs)
  {
    if (thunderboltSerial.available() > 0)
    {
      return true;
    }
    delay(10);
  }
  return false;
}

void writeLine(uint8_t row, const char *fmt, ...);

void showBootMessage(const char *msg)
{
  vfd.clear();
  writeLine(0, "GPSDO TB v%s", SOFTWARE_VERSION);
  writeLine(1, "%s", msg);
  delay(500);
}

void showIpMessage(uint32_t holdMs)
{
  IPAddress ip = WiFi.localIP();
  char ipText[16] = {0};
  snprintf(ipText, sizeof(ipText), "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
  vfd.clear();
  writeLine(0, "IP ADDRESS");
  writeLine(1, "%s", ipText);
  delay(holdMs);
}

void showIpHostnameSplash(uint32_t holdMs)
{
  IPAddress ip = WiFi.localIP();
  char ipText[16] = {0};
  snprintf(ipText, sizeof(ipText), "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);

  const char *hostname = WiFi.getHostname();
  if (hostname == nullptr || hostname[0] == '\0')
  {
    hostname = "unknown";
  }

  bool gpsTimeValid = false;
  const time_t gpsUnix = correctedUnixTime(thunderbolt.getGPSTime(), &gpsTimeValid);
  const time_t nowUnix = gpsTimeValid ? gpsUnix : static_cast<time_t>(rtcFallback.getUnixTime());
  tm timeInfo{};
  char timeText[21] = {0};
  if (gmtime_r(&nowUnix, &timeInfo) != nullptr && (timeInfo.tm_year + 1900) >= 2000)
  {
    strftime(timeText, sizeof(timeText), "%H:%M:%S UTC", &timeInfo);
  }
  else
  {
    snprintf(timeText, sizeof(timeText), "UP %lus", static_cast<unsigned long>(millis() / 1000UL));
  }

  vfd.clear();
  writeLine(0, "%s %s", hostname, ipText);
  writeLine(1, "%s", timeText);
  delay(holdMs);
}

void syncSystemClock()
{
  // Keep ESP32 RTC and TimeLib aligned to Thunderbolt seconds.
  bool timeValid = false;
  time_t gpsUnix = correctedUnixTime(thunderbolt.getGPSTime(), &timeValid);
  if (!timeValid || gpsUnix == 0)
  {
    return;
  }

  static time_t lastSet = 0;
  if (labs(gpsUnix - lastSet) > 0)
  {
    lastSet = gpsUnix;
    rtcFallback.setTime(gpsUnix);
  }
}

const char *healthToShortString(GPSHealth h)
{
  switch (h)
  {
  case HLTH_DOING_FIXES:
    return "Lock";
  case HLTH_NO_GPSTIME:
    return "NoTm";
  case HLTH_PDOP_TOO_HIGH:
    return "PDOP";
  case HLTH_SATELLITES_NONE:
    return "NoSat";
  case HLTH_SATELLITES_ONE:
    return "1Sat";
  case HLTH_SATELLITES_TWO:
    return "2Sat";
  case HLTH_SATELLITES_THREE:
    return "3Sat";
  case HLTH_SATELLITES_OVERDETERMINED:
    return "Odet";
  case static_cast<GPSHealth>(TAIMRejected):
    return "TAIM";
  case HLTH_UNKNOWN:
  default:
    return "Init";
  }
}

GPSHealth deriveHealth(const GPSStatus &s)
{
  if (s.health != HLTH_UNKNOWN)
  {
    return s.health;
  }
  if (s.rcvr_status != Unknown)
  {
    return static_cast<GPSHealth>(s.rcvr_status);
  }
  return HLTH_UNKNOWN;
}

const char *netStatusLabel()
{
  if (wifiReady && ntpReady && tboltTimeValid && tboltTimeAccurate)
  {
    return "NTP";
  }
  if (wifiReady)
  {
    return "WIFI";
  }
  return "OFF";
}

void writeLine(uint8_t row, const char *fmt, ...)
{
  char line[DISPLAY_COLUMNS + 1] = {0};
  va_list args;
  va_start(args, fmt);
  vsnprintf(line, sizeof(line), fmt, args);
  va_end(args);
  const size_t len = strnlen(line, DISPLAY_COLUMNS);
  for (size_t idx = len; idx < DISPLAY_COLUMNS; idx++)
  {
    line[idx] = ' ';
  }
  line[DISPLAY_COLUMNS] = '\0';
  vfd.setCursor(0, row);
  vfd.print(line);
}

void writeCentered(uint8_t row, const char *text)
{
  char line[DISPLAY_COLUMNS + 1] = {0};
  const size_t len = strnlen(text, DISPLAY_COLUMNS);
  const size_t start = (DISPLAY_COLUMNS > len) ? (DISPLAY_COLUMNS - len) / 2 : 0;
  for (size_t idx = 0; idx < DISPLAY_COLUMNS; idx++)
  {
    line[idx] = ' ';
  }
  if (len > 0 && start < DISPLAY_COLUMNS)
  {
    memcpy(line + start, text, len);
  }
  line[DISPLAY_COLUMNS] = '\0';
  vfd.setCursor(0, row);
  vfd.print(line);
}

uint16_t minutesSinceMidnight(const GPSTime &t)
{
  int32_t minutes = static_cast<int32_t>(t.Hour) * 60 + static_cast<int32_t>(t.Minute);
  minutes += TIMEZONE_OFFSET_MINUTES;
  if (DST_ACTIVE)
  {
    minutes += 60;
  }
  minutes %= 1440;
  if (minutes < 0)
  {
    minutes += 1440;
  }
  return static_cast<uint16_t>(minutes);
}

bool isInClockUpdateWindow(const GPSTime &t)
{
  if (!CLOCK_UPDATE_WINDOW_ENABLED || CLOCK_UPDATE_WINDOW_MINUTES == 0)
  {
    return false;
  }
  const uint16_t now = minutesSinceMidnight(t);
  const uint16_t start = CLOCK_UPDATE_START_MINUTES % (24u * 60u);
  const uint16_t end = (start + CLOCK_UPDATE_WINDOW_MINUTES) % (24u * 60u);
  if (start < end)
  {
    return now >= start && now < end;
  }
  return now >= start || now < end;
}

bool isClockworkStable(const GPSStatus &s)
{
  const bool alarmsClear = (s.critical_alarms == 0) && (s.minor_alarms == 0);
  const GPSHealth h = deriveHealth(s);
  return wifiReady && ntpReady && tboltTimeValid && tboltTimeAccurate && alarmsClear && (h == HLTH_DOING_FIXES);
}

bool statusSnapshotChanged(const GPSStatus &s)
{
  StatusSnapshot current;
  current.health = s.health;
  current.n_satellites = s.n_satellites;
  current.critical_alarms = s.critical_alarms;
  current.minor_alarms = s.minor_alarms;
  current.rcvr_status = s.rcvr_status;
  current.disc_mode = s.disc_mode;
  current.disc_activity = s.disc_activity;
  current.wifi_ready = wifiReady;
  current.ntp_ready = ntpReady;

  if (!hasStatusSnapshot)
  {
    lastStatusSnapshot = current;
    hasStatusSnapshot = true;
    return true;
  }

  const bool changed =
      current.health != lastStatusSnapshot.health ||
      current.n_satellites != lastStatusSnapshot.n_satellites ||
      current.critical_alarms != lastStatusSnapshot.critical_alarms ||
      current.minor_alarms != lastStatusSnapshot.minor_alarms ||
      current.rcvr_status != lastStatusSnapshot.rcvr_status ||
      current.disc_mode != lastStatusSnapshot.disc_mode ||
      current.disc_activity != lastStatusSnapshot.disc_activity ||
      current.wifi_ready != lastStatusSnapshot.wifi_ready ||
      current.ntp_ready != lastStatusSnapshot.ntp_ready;

  if (changed)
  {
    lastStatusSnapshot = current;
  }
  return changed;
}

void formatDate(char *out, size_t outSize, const GPSTime &t)
{
  if (DATE_FORMAT_MDY)
  {
    snprintf(out, outSize, "%02u/%02u/%04u", t.Month, t.Day, t.Year);
  }
  else
  {
    snprintf(out, outSize, "%02u/%02u/%04u", t.Day, t.Month, t.Year);
  }
}

time_t computeGpsUnix(const GPSTime &t)
{
  const uint32_t gpsSeconds = t.time_of_week;
  const uint32_t weekSeconds = static_cast<uint32_t>(t.week_no) * SECONDS_PER_WEEK;
  const uint32_t gpsUnix = GPS_EPOCH_UNIX + weekSeconds + gpsSeconds;
  return static_cast<time_t>(gpsUnix - static_cast<uint32_t>(t.utc_offs));
}

time_t correctedUnixTime(const GPSTime &t, bool *validOut)
{
  time_t unixTime = computeGpsUnix(t);
  tm timeInfo{};
  gmtime_r(&unixTime, &timeInfo);

  int year = timeInfo.tm_year + 1900;
  while (year < 2015)
  {
    unixTime += static_cast<time_t>(GPS_ROLLOVER_SECONDS);
    gmtime_r(&unixTime, &timeInfo);
    year = timeInfo.tm_year + 1900;
  }

  const bool valid = (year >= 2015 && year <= 2100);
  if (validOut)
  {
    *validOut = valid;
  }
  return unixTime;
}

void showStatusScreen(const GPSTime &t, const GPSStatus &s)
{
  bool timeValid = false;
  const time_t unixTime = correctedUnixTime(t, &timeValid);
  tboltTimeValid = timeValid;
  const GPSHealth h = deriveHealth(s);
  tboltTimeAccurate = (h == HLTH_DOING_FIXES);
  tm timeInfo{};
  gmtime_r(&unixTime, &timeInfo);
  char timeText[16] = {0};
  char dateText[16] = {0};
  if (timeValid)
  {
    snprintf(timeText, sizeof(timeText), "%02u:%02u:%02u",
             static_cast<unsigned>(timeInfo.tm_hour),
             static_cast<unsigned>(timeInfo.tm_min),
             static_cast<unsigned>(timeInfo.tm_sec));
    snprintf(dateText, sizeof(dateText), "%02u/%02u/%04u",
             static_cast<unsigned>(timeInfo.tm_mon + 1),
             static_cast<unsigned>(timeInfo.tm_mday),
             static_cast<unsigned>(timeInfo.tm_year + 1900));
  }
  else
  {
    snprintf(timeText, sizeof(timeText), "--:--:--");
    snprintf(dateText, sizeof(dateText), "--/--/----");
  }

  writeCentered(0, timeText);
  writeCentered(1, dateText);
}

void showLatLonScreen(const GPSStatus &s)
{
  constexpr double RAD_TO_DEG_F64 = 57.29577951308232;
  auto formatDms = [](double coord, bool isLat, char *out, size_t outSize) {
    if (!isfinite(coord))
    {
      snprintf(out, outSize, "unavailable");
      return;
    }

    const char pos = isLat ? 'N' : 'E';
    const char neg = isLat ? 'S' : 'W';
    const char dir = (coord < 0.0) ? neg : pos;
    double absCoord = fabs(coord);
    uint16_t degrees = static_cast<uint16_t>(absCoord);
    double minutesFloat = (absCoord - static_cast<double>(degrees)) * 60.0;
    uint8_t minutes = static_cast<uint8_t>(minutesFloat);
    double seconds = (minutesFloat - static_cast<double>(minutes)) * 60.0;

    // Normalize rounding edge cases (e.g. 59.9995 -> 60.000).
    if (seconds >= 59.9995)
    {
      seconds = 0.0;
      minutes++;
      if (minutes >= 60)
      {
        minutes = 0;
        degrees++;
      }
    }

    if (isLat)
    {
      snprintf(out, outSize, "%02u %02u %06.3f%c", degrees, minutes, seconds, dir);
    }
    else
    {
      snprintf(out, outSize, "%03u %02u %06.3f%c", degrees, minutes, seconds, dir);
    }
  };

  char latText[24] = {0};
  char lonText[24] = {0};
  const double latDeg = s.latitude * RAD_TO_DEG_F64;
  const double lonDeg = s.longitude * RAD_TO_DEG_F64;
  formatDms(latDeg, true, latText, sizeof(latText));
  formatDms(lonDeg, false, lonText, sizeof(lonText));

  char row0[DISPLAY_COLUMNS + 1] = {0};
  char row1[DISPLAY_COLUMNS + 1] = {0};
  snprintf(row0, sizeof(row0), "LAT: %s", latText);
  snprintf(row1, sizeof(row1), "LON:%s", lonText);
  for (size_t i = strnlen(row0, DISPLAY_COLUMNS); i < DISPLAY_COLUMNS; ++i)
  {
    row0[i] = ' ';
  }
  for (size_t i = strnlen(row1, DISPLAY_COLUMNS); i < DISPLAY_COLUMNS; ++i)
  {
    row1[i] = ' ';
  }
  row0[DISPLAY_COLUMNS] = '\0';
  row1[DISPLAY_COLUMNS] = '\0';

  // Display controller does not provide reverse-video controls; underline labels instead.
  vfd.setCursor(0, 0);
  // vfd.underline();
  vfd.print("LAT:");
  vfd.noUnderline();
  vfd.print(row0 + 4);

  vfd.setCursor(0, 1);
  //vfd.underline();
  vfd.print("LON:");
  vfd.noUnderline();
  vfd.print(row1 + 4);
}

bool formatMaidenhead(double latDeg, double lonDeg, char *out, size_t outSize)
{
  if (!isfinite(latDeg) || !isfinite(lonDeg))
  {
    return false;
  }

  if (latDeg < -90.0 || latDeg > 90.0 || lonDeg < -180.0 || lonDeg > 180.0)
  {
    return false;
  }

  // Keep values inside open interval at the top edge.
  if (latDeg == 90.0)
  {
    latDeg = 89.999999;
  }
  if (lonDeg == 180.0)
  {
    lonDeg = 179.999999;
  }

  const double adjLon = lonDeg + 180.0;
  const double adjLat = latDeg + 90.0;

  const int fieldLon = static_cast<int>(floor(adjLon / 20.0));
  const int fieldLat = static_cast<int>(floor(adjLat / 10.0));
  const double remLonField = fmod(adjLon, 20.0);
  const double remLatField = fmod(adjLat, 10.0);
  const int squareLon = static_cast<int>(floor(remLonField / 2.0));
  const int squareLat = static_cast<int>(floor(remLatField));
  const double remLonSquare = fmod(remLonField, 2.0);
  const double remLatSquare = fmod(remLatField, 1.0);
  const int subsLon = static_cast<int>(floor(remLonSquare * 12.0));
  const int subsLat = static_cast<int>(floor(remLatSquare * 24.0));

  snprintf(out, outSize, "%c%c%d%d%c%c",
           static_cast<char>('A' + fieldLon),
           static_cast<char>('A' + fieldLat),
           squareLon,
           squareLat,
           static_cast<char>('A' + subsLon),
           static_cast<char>('A' + subsLat));
  return true;
}

void showHamPage1(const GPSStatus &s)
{
  constexpr double RAD_TO_DEG_F64 = 57.29577951308232;
  const double latDeg = s.latitude * RAD_TO_DEG_F64;
  const double lonDeg = s.longitude * RAD_TO_DEG_F64;

  char grid[12] = {0};
  const bool hasGrid = formatMaidenhead(latDeg, lonDeg, grid, sizeof(grid));
  char line0[DISPLAY_COLUMNS + 1] = {0};
  char line1[DISPLAY_COLUMNS + 1] = {0};

  snprintf(line0, sizeof(line0), "Grid:%-6s %.7s", hasGrid ? grid : "------", HAM_CALLSIGN);
  snprintf(line1, sizeof(line1), "Sec:%s Cty:%.8s", HAM_ARRL_SECTION, HAM_COUNTY);
  writeLine(0, "%s", line0);
  writeLine(1, "%s", line1);
}

void showHamPage2()
{
  char line0[DISPLAY_COLUMNS + 1] = {0};
  char line1[DISPLAY_COLUMNS + 1] = {0};

  snprintf(line0, sizeof(line0), "State:%s DXCC:%s", HAM_STATE, HAM_DXCC);
  snprintf(line1, sizeof(line1), "%.8s CQ:%s ITU:%s", HAM_COUNTRY, HAM_CQ_ZONE, HAM_ITU_ZONE);
  writeLine(0, "%s", line0);
  writeLine(1, "%s", line1);
}

void showSleepTimeScreen(const GPSTime &t)
{
  bool timeValid = false;
  const time_t unixTime = correctedUnixTime(t, &timeValid);
  tm timeInfo{};
  gmtime_r(&unixTime, &timeInfo);

  char timeText[11] = {0};
  if (timeValid)
  {
    snprintf(timeText, sizeof(timeText), "%02u:%02u:%02u UTC",
             static_cast<unsigned>(timeInfo.tm_hour),
             static_cast<unsigned>(timeInfo.tm_min),
             static_cast<unsigned>(timeInfo.tm_sec));
  }
  else
  {
    snprintf(timeText, sizeof(timeText), "--:--:--");
  }
  writeCentered(0, timeText);

  if (timeValid)
  {
    char dateCore[56] = {0};
    strftime(dateCore, sizeof(dateCore), "%d %A, %B %Y UTC", &timeInfo);
    char longDate[64] = {0};
    snprintf(longDate, sizeof(longDate), " %s ", dateCore);
    const size_t textLen = strnlen(longDate, sizeof(longDate));
    const uint16_t maxOffset = (textLen > DISPLAY_COLUMNS) ? static_cast<uint16_t>(textLen - DISPLAY_COLUMNS) : 0;
    if (sleepDateScrollOffset > maxOffset)
    {
      sleepDateScrollOffset = maxOffset;
    }

    const uint32_t now = millis();
    if (now - lastSleepDateScrollMs >= DATE_SCROLL_INTERVAL_MS)
    {
      if (maxOffset > 0)
      {
        if (sleepDateScrollDir > 0)
        {
          if (sleepDateScrollOffset >= maxOffset)
          {
            sleepDateScrollDir = -1;
          }
          else
          {
            sleepDateScrollOffset++;
          }
        }
        else
        {
          if (sleepDateScrollOffset == 0)
          {
            sleepDateScrollDir = 1;
          }
          else
          {
            sleepDateScrollOffset--;
          }
        }
      }
      lastSleepDateScrollMs = now;
    }
    vfd.scrollText(1, longDate, sleepDateScrollOffset, 0, DISPLAY_COLUMNS, ' ');
  }
  else
  {
    writeLine(1, "-- no valid date --");
  }
}

void showSleepDateScreen(const GPSTime &t)
{
  bool timeValid = false;
  const time_t unixTime = correctedUnixTime(t, &timeValid);
  tm timeInfo{};
  gmtime_r(&unixTime, &timeInfo);

  char dateText[24] = {0};
  if (timeValid)
  {
    if (DATE_FORMAT_MDY)
    {
      snprintf(dateText, sizeof(dateText), "%02u/%02u/%04u UTC",
               static_cast<unsigned>(timeInfo.tm_mon + 1),
               static_cast<unsigned>(timeInfo.tm_mday),
               static_cast<unsigned>(timeInfo.tm_year + 1900));
    }
    else
    {
      snprintf(dateText, sizeof(dateText), "%02u/%02u/%04u UTC",
               static_cast<unsigned>(timeInfo.tm_mday),
               static_cast<unsigned>(timeInfo.tm_mon + 1),
               static_cast<unsigned>(timeInfo.tm_year + 1900));
    }
  }
  else
  {
    snprintf(dateText, sizeof(dateText), "--/--/----");
  }
  writeCentered(0, dateText);

  if (timeValid)
  {
    char dateCore[56] = {0};
    strftime(dateCore, sizeof(dateCore), "%d %A, %B %Y UTC", &timeInfo);
    char longDate[64] = {0};
    snprintf(longDate, sizeof(longDate), " %s ", dateCore);
    const size_t textLen = strnlen(longDate, sizeof(longDate));
    const uint16_t maxOffset = (textLen > DISPLAY_COLUMNS) ? static_cast<uint16_t>(textLen - DISPLAY_COLUMNS) : 0;
    if (sleepDateScrollOffset > maxOffset)
    {
      sleepDateScrollOffset = maxOffset;
    }

    const uint32_t now = millis();
    if (now - lastSleepDateScrollMs >= DATE_SCROLL_INTERVAL_MS)
    {
      if (maxOffset > 0)
      {
        if (sleepDateScrollDir > 0)
        {
          if (sleepDateScrollOffset >= maxOffset)
          {
            sleepDateScrollDir = -1;
          }
          else
          {
            sleepDateScrollOffset++;
          }
        }
        else
        {
          if (sleepDateScrollOffset == 0)
          {
            sleepDateScrollDir = 1;
          }
          else
          {
            sleepDateScrollOffset--;
          }
        }
      }
      lastSleepDateScrollMs = now;
    }
    vfd.scrollText(1, longDate, sleepDateScrollOffset, 0, DISPLAY_COLUMNS, ' ');
  }
  else
  {
    writeLine(1, "-- no valid date --");
  }
}

void showSleepIpScreen()
{
  if (!wifiReady)
  {
    writeCentered(0, "NO WIFI");
    writeLine(1, "");
    return;
  }
  IPAddress ip = WiFi.localIP();
  char ipText[16] = {0};
  snprintf(ipText, sizeof(ipText), "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
  writeCentered(0, "IP ADDRESS");
  writeCentered(1, ipText);
}

static char logLevelChar(int level)
{
  switch (level)
  {
  case LOG_LEVEL_SILENT:
    return 'S';
  case LOG_LEVEL_FATAL:
    return 'F';
  case LOG_LEVEL_ERROR:
    return 'E';
  case LOG_LEVEL_WARNING:
    return 'W';
  case LOG_LEVEL_NOTICE:
    return 'I';
  case LOG_LEVEL_TRACE:
    return 'T';
  case LOG_LEVEL_VERBOSE:
    return 'V';
  default:
    return '?';
  }
}

void appendHtmlRow(String &html, const char *label, const String &value)
{
  html += "<tr><th>";
  html += label;
  html += "</th><td>";
  html += value;
  html += "</td></tr>";
}


static constexpr size_t kCmdMenuInnerWidth = 54;

void appendCmdMenuBorder(String &box)
{
  box += '+';
  for (size_t i = 0; i < kCmdMenuInnerWidth; i++)
  {
    box += '-';
  }
  box += "+\n";
}

void appendCmdMenuLine(String &box, const char *text)
{
  box += '|';
  const size_t len = strlen(text);
  box += text;
  for (size_t i = len; i < kCmdMenuInnerWidth; i++)
  {
    box += ' ';
  }
  box += "|\n";
}

String htmlEscape(const String &in)
{
  String out;
  out.reserve(in.length() + 16);
  for (size_t i = 0; i < in.length(); i++)
  {
    const char c = in[i];
    if (c == '&')
    {
      out += "&amp;";
    }
    else if (c == '<')
    {
      out += "&lt;";
    }
    else if (c == '>')
    {
      out += "&gt;";
    }
    else
    {
      out += c;
    }
  }
  return out;
}

String buildWebStatusPage()
{
  const GPSTime &t = thunderbolt.getGPSTime();
  const GPSStatus &s = thunderbolt.getStatus();
  bool timeValid = false;
  const time_t unixTime = correctedUnixTime(t, &timeValid);
  const GPSHealth health = deriveHealth(s);
  const bool timeAccurate = (health == HLTH_DOING_FIXES);

  tm timeInfo{};
  char timeText[32] = "--:--:-- UTC";
  char dateText[32] = "--/--/----";
  if (timeValid && gmtime_r(&unixTime, &timeInfo) != nullptr)
  {
    strftime(timeText, sizeof(timeText), "%H:%M:%S UTC", &timeInfo);
    strftime(dateText, sizeof(dateText), "%m/%d/%Y", &timeInfo);
  }

  constexpr double RAD_TO_DEG_F64 = 57.29577951308232;
  const double latDeg = s.latitude * RAD_TO_DEG_F64;
  const double lonDeg = s.longitude * RAD_TO_DEG_F64;
  char latText[24] = "unavailable";
  char lonText[24] = "unavailable";
  char gridText[12] = "------";
  if (isfinite(latDeg))
  {
    snprintf(latText, sizeof(latText), "%.6f", latDeg);
  }
  if (isfinite(lonDeg))
  {
    snprintf(lonText, sizeof(lonText), "%.6f", lonDeg);
  }
  formatMaidenhead(latDeg, lonDeg, gridText, sizeof(gridText));

  String html;
  html.reserve(3000);
  html += F(
      "<!doctype html><html><head><meta charset='utf-8'>"
      "<meta name='viewport' content='width=device-width,initial-scale=1'>"
      "<meta http-equiv='refresh' content='5'>"
      "<title>GPSDO Status</title>"
      "<style>"
      "body{font-family:'Courier New',monospace;margin:0;background:#020a18;color:#9fffa1;}"
      "main{max-width:920px;margin:0 auto;padding:24px;}"
      ".hero,.panel,table{background:#000814;border:2px solid #2ecb70;box-shadow:0 0 0 1px #103d22 inset;}"
      ".hero{padding:20px 22px;margin-bottom:18px;}"
      "h1,h2{margin:0 0 10px 0;color:#d6ffd8;} h1{font-size:30px;} h2{font-size:18px;margin-top:18px;letter-spacing:0.08em;}"
      ".clock{font-size:40px;font-weight:700;letter-spacing:0.16em;}"
      ".date{font-size:20px;margin-top:6px;}"
      ".pill{display:inline-block;padding:6px 10px;border:1px solid #2ecb70;background:#071b0f;margin:10px 10px 0 0;}"
      "table{width:100%;border-collapse:collapse;overflow:hidden;}"
      "th,td{padding:10px 12px;border-bottom:1px solid #103d22;text-align:left;vertical-align:top;}"
      "th{width:32%;background:#071b0f;font-weight:600;color:#d6ffd8;} tr:last-child th,tr:last-child td{border-bottom:none;}"
      ".ham-shell{margin-top:18px;padding:18px;background:linear-gradient(180deg,#5f5a49 0%,#494430 100%);border:2px solid #d7c48f;box-shadow:0 0 0 1px #2d2a1c inset,0 10px 24px rgba(0,0,0,0.28);}"
      ".ham-plate{padding:18px 20px;background:linear-gradient(180deg,#857756 0%,#6e6246 52%,#5c523c 100%);border:1px solid #dbc894;box-shadow:0 0 0 1px #403826 inset;}"
      ".ham-title{font-family:Georgia,serif;font-size:22px;letter-spacing:0.18em;text-transform:uppercase;color:#1e1a10;text-align:center;text-shadow:0 1px 0 #d7c48f;margin:0 0 14px 0;}"
      ".ham-sub{font-size:11px;letter-spacing:0.24em;text-transform:uppercase;color:#2f2817;text-align:center;margin:0 0 18px 0;}"
      ".ham-call{font-size:42px;line-height:1;font-weight:700;letter-spacing:0.1em;color:#19150d;text-align:center;text-shadow:0 1px 0 #d9c998;margin:0;}"
      ".ham-grid{font-size:18px;letter-spacing:0.2em;text-align:center;color:#2c2416;margin:8px 0 18px 0;}"
      ".ham-divider{height:2px;background:linear-gradient(90deg,transparent 0%,#e3d2a0 20%,#463d2a 50%,#e3d2a0 80%,transparent 100%);margin:14px 0;}"
      ".ham-dial{display:grid;grid-template-columns:repeat(3,1fr);gap:10px;margin-top:10px;}"
      ".ham-meter{background:rgba(28,23,14,0.18);border:1px solid #dcca98;box-shadow:0 0 0 1px #4f4531 inset;padding:10px 12px;text-align:center;}"
      ".ham-meter .label{display:block;font-size:10px;letter-spacing:0.18em;text-transform:uppercase;color:#322a19;margin-bottom:6px;}"
      ".ham-meter .value{display:block;font-size:17px;color:#120f09;font-weight:700;}"
      ".ham-strip{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-top:12px;}"
      ".ham-note{background:rgba(28,23,14,0.14);border:1px solid #dcca98;box-shadow:0 0 0 1px #4f4531 inset;padding:10px 12px;color:#17120a;min-height:48px;}"
      ".ham-note .label{display:block;font-size:10px;letter-spacing:0.18em;text-transform:uppercase;color:#322a19;margin-bottom:6px;}"
      ".ham-note .value{display:block;font-size:16px;font-weight:700;color:#120f09;}"
      ".cmd-panel{margin-top:14px;padding:14px 16px;}"
      ".cmd-box{white-space:pre;font-family:'Courier New',monospace;line-height:1.35;color:#d6ffd8;margin:0 0 14px 0;}"
      ".cmd-grid{display:flex;flex-wrap:wrap;gap:10px;}"
      ".cmd-grid button{padding:8px 12px;border:1px solid #2ecb70;background:#071b0f;color:#9fffa1;font-family:'Courier New',monospace;cursor:pointer;}"
      ".cmd-grid button:hover{background:#103d22;}"
      "</style></head><body><main>");
  html += "<section class='hero'><h1>GPSDO Status</h1><div class='clock'>";
  html += timeText;
  html += "</div><div class='date'>";
  html += dateText;
  html += "</div>";
  html += "<div class='pill'>Health: ";
  html += healthToShortString(health);
  html += "</div><div class='pill'>Network: ";
  html += netStatusLabel();
  html += "</div><div class='pill'>Sats: ";
  html += String(s.n_satellites);
  html += "</div></section>";

  html += "<h2>Receiver</h2><table>";
  appendHtmlRow(html, "Time valid", timeValid ? "yes" : "no");
  appendHtmlRow(html, "Time accurate", timeAccurate ? "yes" : "no");
  appendHtmlRow(html, "Receiver status", String(static_cast<int>(s.rcvr_status)));
  appendHtmlRow(html, "Discipline mode", String(static_cast<int>(s.disc_mode)));
  appendHtmlRow(html, "Discipline activity", String(static_cast<int>(s.disc_activity)));
  appendHtmlRow(html, "Critical alarms", String(s.critical_alarms));
  appendHtmlRow(html, "Minor alarms", String(s.minor_alarms));
  appendHtmlRow(html, "Parsed packet count", String(tboltPacketCount));
  appendHtmlRow(html, "Last packet ms", String(tboltLastPacketMs));
  appendHtmlRow(html, "WiFi hostname", WiFi.getHostname() ? String(WiFi.getHostname()) : String("unknown"));
  appendHtmlRow(html, "IP address", WiFi.localIP().toString());
  html += "</table>";

  html += "<h2>Location</h2><table>";
  appendHtmlRow(html, "Latitude", String(latText));
  appendHtmlRow(html, "Longitude", String(lonText));
  appendHtmlRow(html, "Maidenhead", String(gridText));
  html += "</table>";

  html += "<div class='ham-shell'><div class='ham-plate'>";
  html += "<div class='ham-title'>Hammarlund Station Panel</div>";
  html += "<div class='ham-sub'>Communications Receiver Auxiliary Readout</div>";
  html += "<div class='ham-call'>";
  html += HAM_CALLSIGN;
  html += "</div>";
  html += "<div class='ham-grid'>GRID ";
  html += gridText;
  html += "</div>";
  html += "<div class='ham-divider'></div>";
  html += "<div class='ham-dial'>";
  html += "<div class='ham-meter'><span class='label'>ARRL Sec</span><span class='value'>";
  html += HAM_ARRL_SECTION;
  html += "</span></div>";
  html += "<div class='ham-meter'><span class='label'>CQ Zone</span><span class='value'>";
  html += HAM_CQ_ZONE;
  html += "</span></div>";
  html += "<div class='ham-meter'><span class='label'>ITU Zone</span><span class='value'>";
  html += HAM_ITU_ZONE;
  html += "</span></div>";
  html += "</div>";
  html += "<div class='ham-strip'>";
  html += "<div class='ham-note'><span class='label'>County / State</span><span class='value'>";
  html += HAM_COUNTY;
  html += ", ";
  html += HAM_STATE;
  html += "</span></div>";
  html += "<div class='ham-note'><span class='label'>Country / DXCC</span><span class='value'>";
  html += HAM_COUNTRY;
  html += " / ";
  html += HAM_DXCC;
  html += "</span></div>";
  html += "</div></div></div>";

  html += "<h2>Station</h2><table>";
  appendHtmlRow(html, "Callsign", String(HAM_CALLSIGN));
  appendHtmlRow(html, "ARRL section", String(HAM_ARRL_SECTION));
  appendHtmlRow(html, "County", String(HAM_COUNTY));
  appendHtmlRow(html, "State", String(HAM_STATE));
  appendHtmlRow(html, "Country", String(HAM_COUNTRY));
  appendHtmlRow(html, "DXCC", String(HAM_DXCC));
  appendHtmlRow(html, "CQ zone", String(HAM_CQ_ZONE));
  appendHtmlRow(html, "ITU zone", String(HAM_ITU_ZONE));
  appendHtmlRow(html, "Software version", String(SOFTWARE_VERSION));
  html += "</table>";

  html += "<h2>Commands</h2><table>";
  appendHtmlRow(html, "Last result", lastCommandResult);
  appendHtmlRow(html, "Serial live mode", serialLiveMode == SerialLiveMode::Log ? "log" : (serialLiveMode == SerialLiveMode::Info ? "info" : "quiet"));
  appendHtmlRow(html, "Available", "help, q, i, l, status, time, wifi, refrsh, tbolt, req25, req26, req1f, req24, reboot");
  html += "</table>";
  String cmdBox;
  appendCmdMenuBorder(cmdBox);
  appendCmdMenuLine(cmdBox, "                  GPSDO COMMAND MENU");
  appendCmdMenuBorder(cmdBox);
  appendCmdMenuLine(cmdBox, " SERIAL: TYPE CMD THEN PRESS <CR> / ENTER");
  appendCmdMenuLine(cmdBox, " WEB:    CLICK A BUTTON");
  appendCmdMenuBorder(cmdBox);
  appendCmdMenuLine(cmdBox, " [Q] QUIET   [I] INFO    [L] LOG");
  appendCmdMenuLine(cmdBox, " [STATUS] [TIME] [WIFI] [REFRSH] [TBOLT]");
  appendCmdMenuLine(cmdBox, " [REQ25] [REQ26] [REQ1F] [REQ24] [REBOOT]");
  appendCmdMenuBorder(cmdBox);
  if (cmdBox.endsWith("\n"))
  {
    cmdBox.remove(cmdBox.length() - 1);
  }
  html += "<div class='panel cmd-panel'><pre class='cmd-box'>";
  html += htmlEscape(cmdBox);
  html += "</pre>";
  html += "<div class='cmd-grid'>";
  const char *commands[] = {"help", "q", "i", "l", "status", "time", "wifi", "refrsh", "tbolt", "req25", "req26", "req1f", "req24", "reboot"};
  for (const char *command : commands)
  {
    html += "<form method='get' action='/cmd' style='margin:0;'>";
    html += "<input type='hidden' name='name' value='";
    html += command;
    html += "'>";
    html += "<button type='submit'>";
    html += "[";
    html += command;
    html += "]";
    html += "</button></form>";
  }
  html += "</div></div></main></body></html>";
  return html;
}

void handleWebRoot()
{
  webServer.send(200, "text/html", buildWebStatusPage());
}

void handleWebCommand()
{
  const String command = webServer.hasArg("name") ? webServer.arg("name") : "";
  runCommand(command);
  webServer.sendHeader("Location", "/");
  webServer.send(303, "text/plain", "");
}

void startWebServer()
{
  if (!wifiReady)
  {
    return;
  }
  if (!webServerStarted)
  {
    webServer.on("/", handleWebRoot);
    webServer.on("/status", handleWebRoot);
    webServer.on("/cmd", handleWebCommand);
    webServer.begin();
    webServerStarted = true;
    Log.notice("WebUI ready: http://%s.local/\n", WIFI_HOSTNAME);
  }
}

void restartNetworkServices()
{
  if (WiFi.status() != WL_CONNECTED)
  {
    return;
  }
  wifiReady = true;
  MDNS.end();
  ntpUdp.close();
  ntpReady = false;
  otaReady = false;
  webServer.stop();
  webServerStarted = false;
  startServices();
}

void logThunderboltStatus()
{
  if (serialLiveMode == SerialLiveMode::Quiet)
  {
    return;
  }
  if (millis() - lastTboltStatusLog < TBOLT_STATUS_LOG_INTERVAL_MS)
  {
    return;
  }
  lastTboltStatusLog = millis();

  const GPSStatus &s = thunderbolt.getStatus();
  if (serialLiveMode == SerialLiveMode::Info)
  {
    Serial.println(buildStatusSummary());
    return;
  }

  Serial.printf("TBOLT status: sats=%d health=%d rcvr=%d disc=%d act=%d alarms=%u/%u\r\n",
                s.n_satellites,
                static_cast<int>(s.health),
                static_cast<int>(s.rcvr_status),
                static_cast<int>(s.disc_mode),
                static_cast<int>(s.disc_activity),
                s.critical_alarms,
                s.minor_alarms);
  Serial.printf("TBOLT parsed: count=%u last_ms=%u\r\n",
                tboltPacketCount,
                tboltLastPacketMs);
#if !MOCK_THUNDERBOLT
  const Thunderbolt::ReportStats &rpt = thunderbolt.getReportStats();
  Serial.printf("TBOLT rpt: 8F-AB=%u 8F-AC=%u 45=%u 4B=%u 46=%u 6D=%u last(ms) AB=%u AC=%u 45=%u 4B=%u 46=%u 6D=%u\r\n",
                rpt.primary_timing,
                rpt.supplemental_timing,
                rpt.software_version,
                rpt.addl_status,
                rpt.health,
                rpt.satellites,
                rpt.last_primary_ms,
                rpt.last_supplemental_ms,
                rpt.last_software_version_ms,
                rpt.last_addl_status_ms,
                rpt.last_health_ms,
                rpt.last_satellites_ms);
  static uint32_t lastUnknownReports = 0;
  static uint32_t lastUnknown8F = 0;
  static uint32_t lastUnknownLogMs = 0;
  const bool unknownChanged = (rpt.unknown_reports != lastUnknownReports) ||
                              (rpt.unknown_subreports_8f != lastUnknown8F);
  const bool periodicUnknownLog = (millis() - lastUnknownLogMs) >= 60000;
  if (unknownChanged || periodicUnknownLog)
  {
    char unkLine[96] = {0};
    snprintf(unkLine, sizeof(unkLine), "TBOLT unk: rpt=%lu last=0x%02X ms=%lu 8F=%lu last=0x%02X ms=%lu",
             static_cast<unsigned long>(rpt.unknown_reports),
             static_cast<unsigned int>(rpt.last_unknown_report),
             static_cast<unsigned long>(rpt.last_unknown_report_ms),
             static_cast<unsigned long>(rpt.unknown_subreports_8f),
             static_cast<unsigned int>(rpt.last_unknown_subreport_8f),
             static_cast<unsigned long>(rpt.last_unknown_subreport_8f_ms));
    Serial.printf("%s\r\n", unkLine);
    lastUnknownReports = rpt.unknown_reports;
    lastUnknown8F = rpt.unknown_subreports_8f;
    lastUnknownLogMs = millis();
  }
#endif
}

void updateDisplay()
{
  const GPSTime &t = thunderbolt.getGPSTime();
  const GPSStatus &s = thunderbolt.getStatus();
  if (showSleepDate)
  {
    showSleepDate = false;
  }
  showStatusScreen(t, s);
}

void setupWifi()
{
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(WIFI_HOSTNAME);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long start = millis();
  showBootMessage("WiFi connect...");

  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000)
  {
    delay(250);
  }

  wifiReady = WiFi.status() == WL_CONNECTED;
  if (!wifiReady)
  {
    showBootMessage("WiFi failed");
    Log.warning("WiFi connect failed\n");
  }
  else
  {
    showBootMessage("WiFi OK");
    showIpHostnameSplash(2000);
    Log.notice("WiFi OK ip=%d.%d.%d.%d host=%s\n",
               WiFi.localIP()[0], WiFi.localIP()[1], WiFi.localIP()[2], WiFi.localIP()[3],
               WiFi.getHostname());
  }
}

void refreshWifiConnection()
{
  wifiRefreshPending = false;
  wifiRefreshInProgress = true;
  ntpReady = false;
  otaReady = false;

  // Tear down the STA interface so the next connection starts a fresh DHCP exchange.
  MDNS.end();
  ntpUdp.close();
  WiFi.disconnect(true, false);
  wifiReady = false;
  delay(100);
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(WIFI_HOSTNAME);
  const bool dhcpConfigured = WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  Log.notice("WiFi refresh started DHCP=%s\n", dhcpConfigured ? "yes" : "no");
}

void startMdns()
{
  if (!wifiReady)
  {
    return;
  }

  if (MDNS.begin(WIFI_HOSTNAME))
  {
    MDNS.addService("ntp", "udp", 123);
  }
}

void startOta()
{
  if (!wifiReady || otaReady)
  {
    return;
  }

  ArduinoOTA.setHostname(WIFI_HOSTNAME);
  ArduinoOTA.begin();
  otaReady = true;
}

void handleNtpPacket(AsyncUDPPacket packet)
{
  uint8_t reply[48] = {0};
  uint32_t secs = 0;
  uint32_t fract = 0;
  bool timeValid = false;
  const time_t unixTime = correctedUnixTime(thunderbolt.getGPSTime(), &timeValid);

  if (!timeValid || !tboltTimeAccurate)
  {
    // Leap indicator = 3 (unsynchronized), stratum = 16 (unspecified)
    reply[0] = 0b11100100;
    reply[1] = 16;
    packet.write(reply, sizeof(reply));
    return;
  }

  secs = unixTime + 2208988800UL;

  // Copy originate timestamp from client (bytes 40-47 of request)
  memcpy(&reply[24], packet.data() + 40, 8);

  // LI=0, Version=4, Mode=4 (server)
  reply[0] = 0b00100100;
  reply[1] = 1;    // stratum (1 = primary ref)
  reply[2] = 4;    // poll interval
  reply[3] = 0xEC; // precision (~-20)

  const uint32_t refSec = htonl(secs);
  const uint32_t refFrac = htonl(fract);
  memcpy(&reply[16], &refSec, 4);  // reference timestamp seconds
  memcpy(&reply[20], &refFrac, 4); // reference fraction

  memcpy(&reply[32], &refSec, 4);  // receive timestamp seconds
  memcpy(&reply[36], &refFrac, 4); // receive fraction
  memcpy(&reply[40], &refSec, 4);  // transmit timestamp seconds
  memcpy(&reply[44], &refFrac, 4); // transmit fraction

  packet.write(reply, sizeof(reply));
}

void startNtpServer()
{
  if (!wifiReady)
  {
    return;
  }

  if (ntpUdp.listen(123))
  {
    ntpUdp.onPacket([](AsyncUDPPacket packet)
                    { handleNtpPacket(packet); });
    ntpReady = true;
    startOta();
  }
  else
  {
    ntpReady = false;
  }
}

void startServices()
{
  startMdns();
  startNtpServer();
  startWebServer();
}

void updateWifiStatus()
{
  const bool connected = WiFi.status() == WL_CONNECTED;
  if (connected == wifiReady)
  {
    return;
  }
  wifiReady = connected;
  if (!wifiReady)
  {
    ntpReady = false;
    otaReady = false;
    return;
  }
  startServices();
  if (wifiRefreshInProgress)
  {
    showIpHostnameSplash(2000);
    wifiRefreshInProgress = false;
  }
}

// --------------------------------------------------------------------------------------
// Arduino setup / loop
// --------------------------------------------------------------------------------------
void setup()
{
  Serial.begin(9600);
  delay(100);
  Log.begin(LOG_LEVEL_WARNING, &Serial);
  Log.setShowLevel(false);
  Log.setPrefix([](Print *out, int level)
                {
    struct tm timeinfo;
    unsigned long ms = millis();
    unsigned long msPart = ms % 1000UL;
    if (getLocalTime(&timeinfo, 0)) {
      char timebuf[20];
      strftime(timebuf, sizeof(timebuf), "%Y%m%d:%H:%M:%S", &timeinfo);
      out->printf("[%s.%03lu-%c] ", timebuf, msPart, logLevelChar(level));
    } else {
      unsigned long totalSeconds = ms / 1000UL;
      unsigned long seconds = totalSeconds % 60UL;
      unsigned long minutes = (totalSeconds / 60UL) % 60UL;
      unsigned long hours = (totalSeconds / 3600UL) % 24UL;
      out->printf("[%02lu:%02lu:%02lu.%03lu-%c]--> ", hours, minutes, seconds, msPart, logLevelChar(level));
    } });
  // Log.setSuffix([](Print *out, int)
  //               { out->print(":^)"); });
  Log.notice("GPSDO boot %s\n", SOFTWARE_VERSION);
  Serial.println("Type `help` for the command list.");

  vfd.begin(DISPLAY_COLUMNS, DISPLAY_ROWS);
  showBootMessage("Booting...");

  thunderboltSerial.begin(TBOLT_BAUD, SERIAL_8N1, TBOLT_RX_PIN, TBOLT_TX_PIN);
  thunderbolt.registerFallback(rtcFallback);
#if !MOCK_THUNDERBOLT
  thunderbolt.setRawByteCallback(rawByteCallback);
#endif
#if MOCK_THUNDERBOLT
  thunderbolt.setPacketBroadcastMask(PBM_PRIMARY_TIMING_INFO | PBM_SUPPLEMENTAL_TIMING_INFO);
  tboltConfigured = true;
#else
  tboltConfigured = false;
#endif

  setupWifi();
  startServices();
  WifiWatchdog.begin(restartNetworkServices);
}

void loop()
{
  bool gotPacket = false;
#if !MOCK_THUNDERBOLT
  if (thunderboltSerial.available() > 0)
  {
    tboltRxSeen = true;
  }
#endif
  gotPacket = thunderbolt.readSerial();

  updateWifiStatus();
  WifiWatchdog.service();

  if (otaReady)
  {
    ArduinoOTA.handle();
  }

  processSerialCommands();

  if (wifiReady)
  {
    webServer.handleClient();
  }

  if (wifiRefreshPending)
  {
    refreshWifiConnection();
  }

  if (gotPacket)
  {
    tboltPacketCount++;
    tboltLastPacketMs = millis();
  }

#if !MOCK_THUNDERBOLT && TBOLT_CONFIGURE_ON_BOOT
  if (!tboltConfigured && millis() > 5000)
  {
    tboltConfigured = thunderbolt.setPacketBroadcastMask(PBM_PRIMARY_TIMING_INFO | PBM_SUPPLEMENTAL_TIMING_INFO);
  }
#endif

#if !MOCK_THUNDERBOLT && TBOLT_DIRECT_MASK
  if (!tboltConfigured && tboltRxSeen && millis() > 5000)
  {
    sendTboltBroadcastMaskDirect(TBOLT_BROADCAST_MASK);
    tboltConfigured = true;
  }
#endif

#if !MOCK_THUNDERBOLT
  if (!tboltSupplementalRequested && tboltRxSeen && millis() > TBOLT_REQ_SUPP_DELAY_MS)
  {
    sendTboltRequestSupplementalDirect();
    tboltSupplementalRequested = true;
  }
#endif

#if !MOCK_THUNDERBOLT
  if (!tboltAdditionalRequested && tboltRxSeen && millis() > TBOLT_REQ_HEALTH_DELAY_MS)
  {
    Log.notice("TBOLT req: 0x25\n");
    thunderbolt.requestAdditionalStatus();
    tboltAdditionalRequested = true;
    tboltLastHealthReqMs = millis();
  }
#endif

#if !MOCK_THUNDERBOLT
  if (tboltAdditionalRequested && (millis() - tboltLastHealthReqMs) >= TBOLT_REQ_HEALTH_INTERVAL_MS)
  {
    Log.notice("TBOLT req: 0x26\n");
    thunderbolt.requestHealth();
    tboltLastHealthReqMs = millis();
  }
#endif

#if !MOCK_THUNDERBOLT
  if (tboltRxSeen && (millis() - tboltLastVersionReqMs) >= TBOLT_REQ_VERSION_INTERVAL_MS)
  {
    Log.notice("TBOLT req: 0x1F\n");
    thunderbolt.requestSoftwareVersion();
    tboltLastVersionReqMs = millis();
  }
#endif

#if !MOCK_THUNDERBOLT
  if (tboltRxSeen && (millis() - tboltLastSelectionReqMs) >= TBOLT_REQ_SELECTION_INTERVAL_MS)
  {
    Log.notice("TBOLT req: 0x24\n");
    thunderbolt.requestGpsSelectionList();
    tboltLastSelectionReqMs = millis();
  }
#endif


  if (gotPacket && millis() - lastRtcSync >= RTC_SYNC_INTERVAL_MS)
  {
    syncSystemClock();
    lastRtcSync = millis();
  }

  // Use RTC fallback if Thunderbolt stops talking.
  thunderbolt.processFallback();

  if (millis() - lastDisplayUpdate >= DISPLAY_INTERVAL_MS)
  {
    updateDisplay();
    lastDisplayUpdate = millis();
  }

  logThunderboltStatus();
}
