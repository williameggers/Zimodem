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

#ifndef ZUSBMSC_H
#define ZUSBMSC_H

struct ZTraceEntry; // for zusbtrace.ino; Arduino's generated prototypes need it in every build

#if ZIMODEM_USB_MSC
// Pocket-Dongle-S3 microSD slot, 4-bit SDMMC wiring.
#define ZUSBMSC_PIN_CLK 17
#define ZUSBMSC_PIN_CMD 18
#define ZUSBMSC_PIN_D0  16
#define ZUSBMSC_PIN_D1  15
#define ZUSBMSC_PIN_D2  48
#define ZUSBMSC_PIN_D3  47

void zusbmscBegin();
# if ZIMODEM_USB_TRACE
struct ZTraceEntry
{
  uint32_t ms;       // when the reply was sent
  uint32_t asked;    // bytes the host asked for or offered
  uint32_t moved;    // bytes queued in the data stage
  uint32_t cardUs;   // time spent in the SD driver
  uint32_t totalUs;  // from the first response to the status
  uint8_t cmd[10];
  uint8_t data[12];  // start of the data sent to the host
  uint8_t status;    // 0 ok, 1 failed, 2 phase error, 0xff none sent
  bool stalled;
};
void zusbTraceBegin();
void zusbTraceInit(int width, int err);
void zusbTraceLost(char why);
void zusbTraceCard(bool writing, unsigned long us, int err);
void zusbTraceDump(ZSerial &out, const char *eol);
# endif
#else
inline void zusbmscBegin() {}
#endif

#endif
