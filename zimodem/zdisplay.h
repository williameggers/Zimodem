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

#ifndef ZDISPLAY_H
#define ZDISPLAY_H

#if ZIMODEM_DISPLAY
// Pocket-Dongle-S3 internal LCD wiring.  These are the pins proven by
// TinyBBS/TinyIRC on the same board.  The panel is an 80x160 ST7735 with
// offsets 26,1,26,1 and is used in 160x80 landscape orientation.
#define ZDISPLAY_PIN_SCLK 10
#define ZDISPLAY_PIN_MOSI 11
#define ZDISPLAY_PIN_CS   12
#define ZDISPLAY_PIN_DC   13
#define ZDISPLAY_PIN_RST  14

void zdisplayBegin();
void zdisplayTick(bool force = false);
bool zdisplayIsEnabled();
void zdisplaySetEnabled(bool enabled);
#else
inline void zdisplayBegin() {}
inline void zdisplayTick(bool force = false) { (void)force; }
inline bool zdisplayIsEnabled() { return false; }
inline void zdisplaySetEnabled(bool enabled) { (void)enabled; }
#endif

#endif
