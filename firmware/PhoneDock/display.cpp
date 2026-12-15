// display.cpp - see display.h
//
//  +------------------------------+
//  |TODAY            ● DOCKED     |   status line
//  |      02:41:17                |   big timer (size 2)
//  |[██████████░░░░░░░░] 67%      |   progress to daily goal
//  |Yday 3:58      Streak 5       |
//  +------------------------------+
#include "display.h"
#include "config.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include <stdio.h>

namespace ui {
namespace {
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
bool ok = false;
bool powered = true;

void hms(char* out, size_t n, uint32_t s) {
  snprintf(out, n, "%02lu:%02lu:%02lu", (unsigned long)(s / 3600), (unsigned long)((s / 60) % 60),
           (unsigned long)(s % 60));
}
void hm(char* out, size_t n, uint32_t s) {
  snprintf(out, n, "%lu:%02lu", (unsigned long)(s / 3600), (unsigned long)((s / 60) % 60));
}
void centered(const char* txt, int y, int size) {
  int16_t x1, y1;
  uint16_t w, h;
  oled.setTextSize(size);
  oled.getTextBounds(txt, 0, y, &x1, &y1, &w, &h);
  oled.setCursor((128 - (int)w) / 2, y);
  oled.print(txt);
}
}  // namespace

bool begin() {
  Wire.begin(PIN_SDA, PIN_SCL);
  ok = oled.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR);
  if (ok) {
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.cp437(true);
    centered("Phone-Free", 18, 2);
    centered("dock", 40, 1);
    oled.display();
  }
  return ok;
}

void draw(const View& v) {
  if (!ok || !powered) return;
  char buf[24];
  oled.clearDisplay();
  oled.setTextSize(1);

  // ---- status line ----
  oled.setCursor(0, 0);
  oled.print("TODAY");
  const char* status;
  if (v.counting) status = "DOCKED";
  else if (v.dockedHere) status = "...";
  else if (v.elsewhere) status = v.elsewhere;
  else status = "away";
  int16_t x1, y1; uint16_t w, h;
  oled.getTextBounds(status, 0, 0, &x1, &y1, &w, &h);
  int sx = 128 - (int)w;
  oled.setCursor(sx, 0);
  oled.print(status);
  if (v.counting || v.elsewhere) oled.fillCircle(sx - 6, 3, 2, SSD1306_WHITE);

  // ---- big timer ----
  hms(buf, sizeof(buf), v.todaySec);
  centered(buf, 14, 2);

  // ---- progress bar ----
  const int bx = 0, by = 36, bw = 100, bh = 8;
  oled.drawRect(bx, by, bw, bh, SSD1306_WHITE);
  uint32_t pct = v.goalSec ? (uint32_t)((uint64_t)v.todaySec * 100 / v.goalSec) : 0;
  int fill = (int)((pct > 100 ? 100 : pct) * (bw - 4) / 100);
  oled.fillRect(bx + 2, by + 2, fill, bh - 4, SSD1306_WHITE);
  oled.setCursor(bw + 4, by);
  if (v.goalMet) oled.print("GOAL");
  else { snprintf(buf, sizeof(buf), "%lu%%", (unsigned long)pct); oled.print(buf); }

  // ---- footer ----
  oled.setCursor(0, 54);
  if (v.setupPortal) {
    oled.print("WiFi: PhoneDock-Setup");
  } else if (!v.clockKnown) {
    oled.print(v.wifiConnected ? "Syncing clock..." : "No WiFi - counting");
  } else {
    hm(buf, sizeof(buf), v.yesterdaySec);
    oled.print("Yday ");
    oled.print(buf);
    snprintf(buf, sizeof(buf), "Streak %u", (unsigned)(v.streak + (v.goalMet ? 1 : 0)));
    oled.getTextBounds(buf, 0, 0, &x1, &y1, &w, &h);
    oled.setCursor(128 - (int)w, 54);
    oled.print(buf);
  }
  oled.display();
}

void setDim(bool dim) {
  if (ok) oled.dim(dim);
}

void setPower(bool on) {
  if (!ok || on == powered) return;
  powered = on;
  oled.ssd1306_command(on ? SSD1306_DISPLAYON : SSD1306_DISPLAYOFF);
}

}  // namespace ui
