// sync.h - Version 2: share one daily total between docks over UDP broadcast
#pragma once
#include <stdint.h>
#include "dock_logic.h"

namespace dsync {

struct PeerStatus {
  bool phoneElsewhere = false;   // some other dock currently has the phone
  char where[16] = {0};          // its DOCK_NAME
  uint8_t peers = 0;             // docks heard from recently
};

void begin(const char* dockName);
// Call every loop. Broadcasts our snapshot periodically (or immediately if
// `changed`), and merges any received peer snapshots into `tracker`.
// Returns true if a peer changed our totals.
bool loop(dock::DayTracker& tracker, bool dockedHere, bool changed, uint32_t nowMs);
const PeerStatus& status();

}  // namespace dsync
