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

#if ZIMODEM_USB_MSC && ZIMODEM_USB_TRACE
// Optional diagnostics for the USB drive, off by default.  Watches TinyUSB's transfers on the
// mass storage endpoints (by linker wrap, see platformio.ini) and keeps the
// first and the most recent commands for AT+USBTRACE.

#include "soc/usb_struct.h"

#define ZTRACE_KEEP 60    // of the first commands, and again of the latest
#define ZTRACE_LOSSES 3   // card losses to keep the lead-up to
#define ZTRACE_LEADUP 16  // commands to keep before each

struct ZTraceCard { uint32_t count, errors, maxUs; uint64_t us; int lastErr; };

static ZTraceEntry *ztrace = NULL;
static uint32_t ztraceCount = 0;
static uint32_t ztracePolls = 0;
static ZTraceCard ztraceCard[2];
static ZTraceEntry ztraceCur;
static bool ztraceOpen = false;
static uint32_t ztraceStartUs = 0;
static uint32_t ztraceCardUs = 0;
static const uint8_t *ztraceCbw = NULL; // where TinyUSB receives commands

static uint32_t ztracePollMs = 0; // last TEST UNIT READY that succeeded
static uint32_t ztraceLastMs = 0; // last transfer queued on the drive's endpoints
static uint8_t ztraceLastEp = 0;
static uint16_t ztraceLastLen = 0;
static uint32_t ztraceUsb[4];     // started, stopped, suspended, resumed
static uint32_t ztraceUsbMs[4];

static void ztraceOnUsb(void *arg, esp_event_base_t base, int32_t id, void *data)
{
  int i = (id == ARDUINO_USB_STARTED_EVENT) ? 0 : (id == ARDUINO_USB_STOPPED_EVENT) ? 1 :
          (id == ARDUINO_USB_SUSPEND_EVENT) ? 2 : 3;
  ztraceUsb[i]++;
  ztraceUsbMs[i] = millis();
}

void zusbTraceBegin()
{
  USB.onEvent(ztraceOnUsb);
}

// Card start-up attempts at each bus width, and times a working card was lost.
struct ZTraceInit
{
  uint32_t tries, fails, firstFailMs, lastFailMs;
  int firstErr, lastErr;
};
static ZTraceInit ztraceInit[2]; // 4-bit, 1-bit
static uint32_t ztraceLost = 0;
static uint32_t ztraceLostMs = 0;
static char ztraceLostWhy = '-'; // S=status check, T=transfer

void zusbTraceInit(int width, int err)
{
  ZTraceInit &t = ztraceInit[(width == 4)?0:1];
  t.tries++;
  if(err == ESP_OK)
    return;
  t.lastErr = err;
  t.lastFailMs = millis();
  if(t.fails++ == 0)
  {
    t.firstErr = err;
    t.firstFailMs = t.lastFailMs;
  }
}

static ZTraceEntry ztraceAtLoss[ZTRACE_LOSSES][ZTRACE_LEADUP];

static ZTraceEntry &ztraceEntry(uint32_t i)
{
  return ztrace[(i < ZTRACE_KEEP) ? i : (ZTRACE_KEEP + ((i - ZTRACE_KEEP) % ZTRACE_KEEP))];
}

void zusbTraceLost(char why)
{
  if((ztraceLost < ZTRACE_LOSSES) && (ztrace != NULL))
  {
    uint32_t count = ztraceCount;
    for(uint32_t i=0;(i<ZTRACE_LEADUP)&&(i<count);i++)
      ztraceAtLoss[ztraceLost][ZTRACE_LEADUP-1-i] = ztraceEntry(count-1-i);
  }
  ztraceLost++;
  ztraceLostMs = millis();
  ztraceLostWhy = why;
}

void zusbTraceCard(bool writing, unsigned long us, int err)
{
  ZTraceCard &c = ztraceCard[writing?1:0];
  c.count++;
  c.us += us;
  if(us > c.maxUs)
    c.maxUs = us;
  if(err != ESP_OK)
  {
    c.errors++;
    c.lastErr = err;
  }
  ztraceCardUs += us;
}

static void ztraceClose(uint8_t status)
{
  ztraceOpen = false;
  if((ztraceCur.cmd[0] == 0) && (status == 0))
  {
    ztracePolls++; // successful TEST UNIT READY
    ztracePollMs = millis();
    return;
  }
  if(ztrace == NULL)
    ztrace = (ZTraceEntry *)calloc(ZTRACE_KEEP*2, sizeof(ZTraceEntry));
  if(ztrace == NULL)
    return;
  ztraceCur.ms = millis();
  ztraceCur.status = status;
  ztraceCur.cardUs = ztraceCardUs;
  ztraceCur.totalUs = micros() - ztraceStartUs;
  uint32_t slot = ztraceCount;
  if(slot >= ZTRACE_KEEP)
    slot = ZTRACE_KEEP + ((slot - ZTRACE_KEEP) % ZTRACE_KEEP);
  ztrace[slot] = ztraceCur;
  ztraceCount++;
}

// A command has arrived if TinyUSB acts on the endpoints after waiting for one.
static void ztraceOpenIfNew()
{
  if(ztraceOpen || (ztraceCbw == NULL) || (memcmp(ztraceCbw,"USBC",4) != 0))
    return;
  memset(&ztraceCur, 0, sizeof(ztraceCur));
  memcpy(&ztraceCur.asked, ztraceCbw+8, 4);
  memcpy(ztraceCur.cmd, ztraceCbw+15, sizeof(ztraceCur.cmd));
  ztraceStartUs = micros();
  ztraceOpen = true;
}

extern "C" bool __real_usbd_edpt_xfer(uint8_t rhport, uint8_t ep, uint8_t *buffer, uint16_t len);
extern "C" bool __wrap_usbd_edpt_xfer(uint8_t rhport, uint8_t ep, uint8_t *buffer, uint16_t len)
{
  if((ep & 0x7f) == 1) // the drive's endpoints; the modem port uses 3 to 5
  {
    ztraceLastMs = millis();
    ztraceLastEp = ep;
    ztraceLastLen = len;
    if((ep == 0x01) && (len == 31))
    {
      if(ztraceOpen)
        ztraceClose(0xff);
      ztraceCbw = buffer;
      ztraceCardUs = 0;
    }
    else
    {
      ztraceOpenIfNew();
      if((ep == 0x81) && (len == 13) && (memcmp(buffer,"USBS",4) == 0))
      {
        if(ztraceOpen)
          ztraceClose(buffer[12]);
        ztraceCbw = NULL;
      }
      else
      {
        if((ep == 0x81) && (ztraceCur.moved == 0))
          memcpy(ztraceCur.data, buffer, (len < sizeof(ztraceCur.data))?len:sizeof(ztraceCur.data));
        ztraceCur.moved += len;
      }
    }
  }
  return __real_usbd_edpt_xfer(rhport, ep, buffer, len);
}

extern "C" void __real_usbd_edpt_stall(uint8_t rhport, uint8_t ep);
extern "C" void __wrap_usbd_edpt_stall(uint8_t rhport, uint8_t ep)
{
  if((ep & 0x7f) == 1)
  {
    ztraceOpenIfNew();
    ztraceCur.stalled = true;
  }
  __real_usbd_edpt_stall(rhport, ep);
}

static void ztracePrint(ZSerial &out, const ZTraceEntry &e, const char *eol)
{
  char cmd[21], data[25];
  for(int b=0;b<10;b++)
    sprintf(cmd+(b*2),"%02x",e.cmd[b]);
  for(int b=0;b<12;b++)
    sprintf(data+(b*2),"%02x",e.data[b]);
  out.printf("%u %s %u/%u %x%s %u/%u %s%s", (unsigned)e.ms, cmd, (unsigned)e.asked,
             (unsigned)e.moved, e.status, e.stalled?"S":"", (unsigned)e.cardUs,
             (unsigned)e.totalUs, data, eol);
}

void zusbTraceDump(ZSerial &out, const char *eol)
{
  uint32_t count = ztraceCount;
  out.printf("up=%lums card=%s ejected=%d sectors=%u khz=%d width=%d%s", millis(),
             zmscReady?"ready":"none", (int)zmscEjected, (unsigned)zmscCard.csd.capacity,
             (int)zmscCard.max_freq_khz, 1<<zmscCard.log_bus_width, eol);
  for(int i=0;i<2;i++)
  {
    ZTraceInit &t = ztraceInit[i];
    out.printf("init %d-bit: tries=%u fails=%u first=0x%x@%ums last=0x%x@%ums%s", i?1:4, (unsigned)t.tries,
               (unsigned)t.fails, t.firstErr, (unsigned)t.firstFailMs, t.lastErr, (unsigned)t.lastFailMs, eol);
  }
  out.printf("lost=%u@%ums why=%c%s", (unsigned)ztraceLost, (unsigned)ztraceLostMs, ztraceLostWhy, eol);
  for(int i=0;i<2;i++)
  {
    ZTraceCard &c = ztraceCard[i];
    out.printf("%s: n=%u avg=%uus max=%uus errors=%u last=0x%x%s", i?"write":"read",
               (unsigned)c.count, (unsigned)(c.count?(c.us/c.count):0), (unsigned)c.maxUs,
               (unsigned)c.errors, c.lastErr, eol);
  }
  out.printf("commands=%u polls=%u lastpoll=%ums%s", (unsigned)count, (unsigned)ztracePolls,
             (unsigned)ztracePollMs, eol);
  static const char *const names[4] = {"started","stopped","suspended","resumed"};
  for(int i=0;i<4;i++)
    out.printf("%s=%u@%ums%s", names[i], (unsigned)ztraceUsb[i], (unsigned)ztraceUsbMs[i], (i<3)?" ":eol);
  out.printf("queued ep=%02x len=%u at=%ums open=%d%s", ztraceLastEp, (unsigned)ztraceLastLen,
             (unsigned)ztraceLastMs, (int)ztraceOpen, eol);
  out.printf("in: ctl=%08x int=%08x siz=%08x out: ctl=%08x int=%08x siz=%08x mask=%08x%s",
             (unsigned)USB0.in_ep_reg[1].diepctl, (unsigned)USB0.in_ep_reg[1].diepint,
             (unsigned)USB0.in_ep_reg[1].dieptsiz, (unsigned)USB0.out_ep_reg[1].doepctl,
             (unsigned)USB0.out_ep_reg[1].doepint, (unsigned)USB0.out_ep_reg[1].doeptsiz,
             (unsigned)USB0.dtknqr4_fifoemptymsk, eol);
  for(uint32_t l=0;(l<ztraceLost)&&(l<ZTRACE_LOSSES);l++)
  {
    out.printf("before loss %u:%s", (unsigned)(l+1), eol);
    for(int i=0;i<ZTRACE_LEADUP;i++)
      if(ztraceAtLoss[l][i].ms != 0)
        ztracePrint(out, ztraceAtLoss[l][i], eol);
  }
  out.printf("ms cmd asked/moved status card/total us data%s", eol);
  uint32_t first = (count > ZTRACE_KEEP*2) ? (count - ZTRACE_KEEP) : ZTRACE_KEEP;
  for(uint32_t i=0;(ztrace != NULL)&&(i<count);i++)
  {
    if((i == ZTRACE_KEEP) && (first > i))
    {
      out.printf("... %u skipped ...%s", (unsigned)(first-i), eol);
      i = first;
    }
    ztracePrint(out, ztraceEntry(i), eol);
  }
}

#endif
