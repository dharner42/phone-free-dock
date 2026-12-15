// display.h - 128x64 SSD1306 screen layout
#pragma once
#include <stdint.h>

namespace ui {

struct View {
  uint32_t todaySec;
  uint32_t yesterdaySec;
  uint32_t goalSec;
  uint16_t streak;
  bool goalMet;
  bool dockedHere;      // switch pressed
  bool counting;        // docked and past the settle time
  bool clockKnown;
  bool wifiConnected;
  bool setupPortal;     // Wi-Fi setup portal is open
  const char* elsewhere;  // name of another dock holding the phone, or nullptr
  uint8_t peers;
};

bool begin();
void draw(const View& v);
void setDim(bool dim);
void setPower(bool on);

}  // namespace ui
