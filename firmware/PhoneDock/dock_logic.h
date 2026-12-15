// dock_logic.h - pure C++ timing logic (no Arduino dependencies, unit-testable)
#pragma once
#include <stdint.h>

namespace dock {

// Days since 1970-01-01 for a civil (local) date. Used as the "day key".
int32_t daysFromCivil(int y, unsigned m, unsigned d);

// Debounces a raw switch reading.
class Debouncer {
 public:
  explicit Debouncer(uint32_t ms = 50) : ms_(ms) {}
  // Returns the stable state.
  bool update(bool raw, uint32_t nowMs);
  bool state() const { return stable_; }
 private:
  uint32_t ms_;
  bool stable_ = false, last_ = false;
  uint32_t changedAt_ = 0;
};

// What gets persisted / broadcast.
struct Snapshot {
  int32_t day = 0;          // daysFromCivil of "today" (0 = unknown)
  uint32_t todayMs = 0;     // credited milliseconds today (max ~86.4M)
  uint32_t yesterdaySec = 0;
  uint16_t streak = 0;      // consecutive completed days that met the goal
  uint32_t todaySec() const { return todayMs / 1000; }
};

// Tracks docked time for the current local day.
//   - Call tick() often (e.g. every 100 ms) with the debounced switch state
//     and the current day key (0 while the clock is not yet known).
//   - A dock only "counts" once it has been continuously docked for
//     minDockMs; that settling time is then back-credited.
//   - Time accrued before the clock is known is held as "pending" and
//     added to the day once the day key arrives.
class DayTracker {
 public:
  DayTracker(uint32_t goalSec, uint32_t minDockMs = 3000)
      : goalSec_(goalSec), minDockMs_(minDockMs) {}

  void restore(const Snapshot& s) { snap_ = s; todayMs_ = s.todayMs; }
  void tick(uint32_t nowMs, bool docked, int32_t day);

  // Multi-dock: merge a peer's view. Same day -> keep the larger total.
  // Returns true if our state changed.
  bool mergeRemote(const Snapshot& remote);

  Snapshot snapshot() const;
  bool counting() const { return counting_; }      // phone docked here and credited
  bool goalMet() const { return snapshot().todaySec() >= goalSec_; }
  uint32_t goalSec() const { return goalSec_; }
  uint64_t pendingMs() const { return pendingMs_; }

 private:
  void rollTo(int32_t day);
  void credit(uint64_t ms);

  Snapshot snap_;
  uint64_t todayMs_ = 0;
  uint64_t pendingMs_ = 0;
  uint32_t goalSec_, minDockMs_;
  uint32_t lastMs_ = 0;
  bool started_ = false;
  bool docked_ = false, counting_ = false;
  uint32_t dockedSince_ = 0;
};

}  // namespace dock
