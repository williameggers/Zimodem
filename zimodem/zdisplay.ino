/*
   Copyright 2016-2026 Bo Zimmerman

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

     http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License.
*/

#if ZIMODEM_DISPLAY

#include <Arduino_GFX_Library.h>

// Proven Pocket-Dongle-S3 panel setup from TinyBBS/TinyIRC:
// native 80x160 ST7735 with offsets 26,1,26,1, used as 160x80 landscape.
#define ZD_COLOR_BLACK  0x0000
#define ZD_COLOR_WHITE  0xFFFF
#define ZD_COLOR_GRAY   0x8410
#define ZD_COLOR_CYAN   0x07FF
#define ZD_COLOR_GREEN  0x07E0
#define ZD_COLOR_AMBER  0xFD20
#define ZD_COLOR_RED    0xF800
#define ZD_COLOR_YELLOW 0xFFE0

#define ZD_REFRESH_MS 1000
#define ZD_FIELD_COUNT 6

static Arduino_DataBus *zdisplayBus = nullptr;
static Arduino_GFX *zdisplayGfx = nullptr;
static bool zdisplayInitAttempted = false;
static bool zdisplayReady = false;
static unsigned long zdisplayLastMs = 0;
static bool zdisplayFirstDraw = true;
static bool zdisplayEnabled = true;

static bool zdisplayHeaderDrawn = false;
static char zdisplayLastHeader[48];
static bool zdisplayFieldDrawn[ZD_FIELD_COUNT];
static char zdisplayLastField[ZD_FIELD_COUNT][48];

enum ZDisplayWifiState
{
  ZD_WIFI_UNCONFIGURED,
  ZD_WIFI_CONNECTED,
  ZD_WIFI_CONNECTING,
  ZD_WIFI_RETRY,
  ZD_WIFI_FAILED
};

static void zdisplayDrawText(int x, int y, const char *text, uint16_t color)
{
  zdisplayGfx->setTextSize(1);
  zdisplayGfx->setTextColor(color);
  zdisplayGfx->setCursor(x, y);
  zdisplayGfx->print(text);
}

static void zdisplayCopyText(char *dst, size_t dstSize, const char *src)
{
  if(dstSize == 0)
    return;
  if(src == nullptr)
    src = "";
  size_t i = 0;
  while((src[i] != 0) && (i + 1 < dstSize))
  {
    uint8_t c = (uint8_t)src[i];
    dst[i] = ((c >= 32) && (c <= 126)) ? (char)c : '?';
    i++;
  }
  dst[i] = 0;
}

static bool zdisplayHasIP()
{
  IPAddress ip = WiFi.localIP();
  return (ip[0] | ip[1] | ip[2] | ip[3]) != 0;
}

static int zdisplayWifiState()
{
  if(wifiConnecting)
    return ZD_WIFI_CONNECTING;
  if((WiFi.status() == WL_CONNECTED) && zdisplayHasIP())
    return ZD_WIFI_CONNECTED;
  if(wifiSSI.length() == 0)
  {
    // A manual ATW attempt can fail before any SSID is stored.
    if((lastConnectAttempt > 0)
    && (wifiLastStatus != WL_IDLE_STATUS)
    && (wifiLastStatus != WL_CONNECTED))
      return ZD_WIFI_FAILED;
    return ZD_WIFI_UNCONFIGURED;
  }
  if((nextReconnectDelay > 0) && (lastConnectAttempt > 0))
    return ZD_WIFI_RETRY;
  return ZD_WIFI_FAILED;
}

static unsigned long zdisplayRetrySeconds()
{
  if((lastConnectAttempt == 0) || (nextReconnectDelay == 0))
    return 0;
  unsigned long now = millis();
  if(lastConnectAttempt > now)
    return (nextReconnectDelay + 999) / 1000;
  unsigned long elapsed = now - lastConnectAttempt;
  if(elapsed >= nextReconnectDelay)
    return 0;
  return (nextReconnectDelay - elapsed + 999) / 1000;
}

static const char *zdisplayFailureText()
{
  switch(wifiLastStatus)
  {
    case WL_NO_SSID_AVAIL:
      return "NO AP";
    case WL_CONNECT_FAILED:
      return "CONNECT FAIL";
    default:
      return "OFFLINE";
  }
}

static const char *zdisplayModeName()
{
  if(currMode == &commandMode)
    return "COMMAND";
  if(currMode == &streamMode)
    return "STREAM";
  if(currMode == &configMode)
    return "CONFIG";
  if(currMode == &printMode)
    return "PRINT";
#if INCLUDE_SD_SHELL
  if(currMode == &browseMode)
    return "BROWSE";
# if INCLUDE_HOSTCM
  if(currMode == &hostcmMode)
    return "HOSTCM";
# endif
# if INCLUDE_FTP
  if(currMode == &comet64Mode)
    return "COMET64";
# endif
#endif
#if INCLUDE_SLIP
  if(currMode == &slipMode)
    return "SLIP";
#endif
#if INCLUDE_PPP
  if(currMode == &pppMode)
    return "PPP";
#endif
#if INCLUDE_IRCC
  if(currMode == &ircMode)
    return "IRC";
#endif
  return "ACTIVE";
}

static int zdisplayLinkCount()
{
  int count = 0;
  for(WiFiClientNode *conn = conns; conn != nullptr; conn = conn->next)
  {
    if(conn->isAnswered()
    && !conn->isMarkedForDisconnect()
    && conn->isConnected())
      count++;
  }
  return count;
}

static void zdisplayFormatIP(char *buf, size_t bufSize, bool connected)
{
  if(!connected)
  {
    snprintf(buf, bufSize, "--");
    return;
  }
  IPAddress ip = WiFi.localIP();
  snprintf(buf, bufSize, "%u.%u.%u.%u", (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3]);
}

static void zdisplayFormatTime(char *buf, size_t bufSize)
{
  if(zclock.isTimeSet())
  {
    DateTimeClock &clock = zclock.getCurrentTime();
    snprintf(buf, bufSize, "%02d:%02d:%02d", clock.getHour(), clock.getMinute(), clock.getSecond());
    return;
  }
  unsigned long totalSecs = millis() / 1000;
  unsigned long hours = totalSecs / 3600;
  unsigned long minutes = (totalSecs / 60) % 60;
  unsigned long seconds = totalSecs % 60;
  if(hours > 99)
    snprintf(buf, bufSize, "%luh%02lum", hours, minutes);
  else
    snprintf(buf, bufSize, "%02lu:%02lu:%02lu", hours, minutes, seconds);
}

static void zdisplayDrawHeader()
{
  char status[20];
  uint16_t color = ZD_COLOR_WHITE;
  bool connected = false;

  switch(zdisplayWifiState())
  {
    case ZD_WIFI_UNCONFIGURED:
      snprintf(status, sizeof(status), "NO WIFI");
      color = ZD_COLOR_AMBER;
      break;
    case ZD_WIFI_CONNECTED:
      snprintf(status, sizeof(status), "ONLINE");
      color = ZD_COLOR_GREEN;
      connected = true;
      break;
    case ZD_WIFI_CONNECTING:
      snprintf(status, sizeof(status), "CONNECTING");
      color = ZD_COLOR_YELLOW;
      break;
    case ZD_WIFI_RETRY:
    {
      unsigned long secs = zdisplayRetrySeconds();
      snprintf(status, sizeof(status), "RETRY %lus", secs);
      color = ZD_COLOR_AMBER;
      break;
    }
    default:
      snprintf(status, sizeof(status), "%s", zdisplayFailureText());
      color = ZD_COLOR_RED;
      break;
  }

  char rssi[16] = "";
  if(connected)
    snprintf(rssi, sizeof(rssi), "%ddBm", (int)WiFi.RSSI());

  char cache[48];
  snprintf(cache, sizeof(cache), "%s|%s|%u", status, rssi, (unsigned)color);
  if(zdisplayHeaderDrawn
  && (strcmp(cache, zdisplayLastHeader) == 0))
    return;

  zdisplayGfx->fillRect(0, 0, 160, 10, ZD_COLOR_BLACK);
  zdisplayDrawText(4, 0, "ZIMODEM", ZD_COLOR_CYAN);
  zdisplayDrawText(54, 0, status, color);
  if(rssi[0] != 0)
    zdisplayDrawText(116, 0, rssi, ZD_COLOR_WHITE);

  strncpy(zdisplayLastHeader, cache, sizeof(zdisplayLastHeader) - 1);
  zdisplayLastHeader[sizeof(zdisplayLastHeader) - 1] = 0;
  zdisplayHeaderDrawn = true;
}

static void zdisplayDrawField(int index, int y, const char *label, const char *value, uint16_t color)
{
  if((value == nullptr) || (value[0] == 0))
    value = "--";

  char cache[48];
  snprintf(cache, sizeof(cache), "%s|%s|%u", label, value, (unsigned)color);
  if(zdisplayFieldDrawn[index]
  && (strcmp(cache, zdisplayLastField[index]) == 0))
    return;

  zdisplayGfx->fillRect(0, y, 160, 9, ZD_COLOR_BLACK);
  zdisplayDrawText(4, y, label, ZD_COLOR_GRAY);
  zdisplayDrawText(40, y, value, color);

  strncpy(zdisplayLastField[index], cache, sizeof(zdisplayLastField[index]) - 1);
  zdisplayLastField[index][sizeof(zdisplayLastField[index]) - 1] = 0;
  zdisplayFieldDrawn[index] = true;
}

bool zdisplayIsEnabled()
{
  return zdisplayEnabled;
}

void zdisplaySetEnabled(bool enabled)
{
  if(zdisplayEnabled == enabled)
    return;
  zdisplayEnabled = enabled;
  if(!zdisplayReady)
    return;
  if(!zdisplayEnabled)
  {
    zdisplayGfx->fillScreen(ZD_COLOR_BLACK);
    return;
  }
  memset(zdisplayLastHeader, 0, sizeof(zdisplayLastHeader));
  memset(zdisplayFieldDrawn, 0, sizeof(zdisplayFieldDrawn));
  memset(zdisplayLastField, 0, sizeof(zdisplayLastField));
  zdisplayHeaderDrawn = false;
  zdisplayFirstDraw = true;
  zdisplayLastMs = 0;
}

void zdisplayBegin()
{
  if(zdisplayInitAttempted)
    return;
  zdisplayInitAttempted = true;
  zdisplayBus = new Arduino_ESP32SPI(ZDISPLAY_PIN_DC, ZDISPLAY_PIN_CS,
      ZDISPLAY_PIN_SCLK, ZDISPLAY_PIN_MOSI, GFX_NOT_DEFINED);
  if(zdisplayBus == nullptr)
    return;
  zdisplayGfx = new Arduino_ST7735(zdisplayBus, ZDISPLAY_PIN_RST,
      0, true, 80, 160, 26, 1, 26, 1);
  if(zdisplayGfx == nullptr)
    return;
  if(!zdisplayGfx->begin())
  {
    // Do not delete here: begin() may already have attached an APB callback.
    debugPrintf("Display init failed; continuing without status display.\r\n");
    return;
  }
  zdisplayGfx->setRotation(1);
  zdisplayGfx->fillScreen(ZD_COLOR_BLACK);
  zdisplayDrawText(4, 20, "ZIMODEM " ZIMODEM_VERSION, ZD_COLOR_CYAN);
  zdisplayDrawText(4, 36, "DISPLAY OK", ZD_COLOR_GREEN);
  zdisplayDrawText(4, 52, "STARTING...", ZD_COLOR_WHITE);

  memset(zdisplayLastHeader, 0, sizeof(zdisplayLastHeader));
  memset(zdisplayFieldDrawn, 0, sizeof(zdisplayFieldDrawn));
  memset(zdisplayLastField, 0, sizeof(zdisplayLastField));
  zdisplayHeaderDrawn = false;
  zdisplayFirstDraw = true;
  zdisplayLastMs = 0;
  zdisplayReady = true;
}

void zdisplayTick(bool force)
{
  if((!zdisplayReady) || (!zdisplayEnabled))
    return;
  unsigned long now = millis();
  if(!force && ((unsigned long)(now - zdisplayLastMs) < ZD_REFRESH_MS))
    return;
  zdisplayLastMs = now;

  if(zdisplayFirstDraw)
  {
    zdisplayGfx->fillScreen(ZD_COLOR_BLACK);
    zdisplayFirstDraw = false;
  }

  zdisplayDrawHeader();

  int state = zdisplayWifiState();
  bool connected = (state == ZD_WIFI_CONNECTED);
  char value[40];

  char ssid[21];
  zdisplayCopyText(ssid, sizeof(ssid), wifiSSI.c_str());
  if(ssid[0] == 0)
    snprintf(ssid, sizeof(ssid), "%s", "(none)");
  zdisplayDrawField(0, 10, "SSID", ssid, ZD_COLOR_WHITE);

  zdisplayFormatIP(value, sizeof(value), connected);
  zdisplayDrawField(1, 20, "IP", value, ZD_COLOR_WHITE);

  snprintf(value, sizeof(value), "%d", baudRate);
  zdisplayDrawField(2, 30, "SER", value, ZD_COLOR_YELLOW);

  int links = zdisplayLinkCount();
  snprintf(value, sizeof(value), "%d open", links);
  zdisplayDrawField(3, 40, "LINK", value, (links > 0) ? ZD_COLOR_CYAN : ZD_COLOR_GRAY);

  zdisplayDrawField(4, 50, "MODE", zdisplayModeName(), ZD_COLOR_WHITE);

  zdisplayFormatTime(value, sizeof(value));
  zdisplayDrawField(5, 60, zclock.isTimeSet() ? "TIME" : "UP", value, ZD_COLOR_WHITE);
}

#else

// Keep an empty translation unit when the display is disabled.
typedef int zdisplay_disabled_t;

#endif
