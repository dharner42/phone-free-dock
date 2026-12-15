// dock_logic.cpp - see dock_logic.h
#include "dock_logic.h"

namespace dock {

// Howard Hinnant's days_from_civil algorithm.
int32_t daysFromCivil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  const int era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (int32_t)doe - 719468;
}

bool Debouncer::update(bool raw, uint32_t nowMs) {
  if (raw != last_) {
    last_ = raw;
    changedAt_ = nowMs;
  } else if (raw != stable_ && (uint32_t)(nowMs - changedAt_) >= ms_) {
    stable_ = raw;
  }
  return stable_;
}

void DayTracker::credit(uint64_t ms) {
  if (snap_.day == 0) {
    pendingMs_ += ms;
  } else {
    todayMs_ += ms;
  }
}

void DayTracker::rollTo(int32_t day) {
  if (snap_.day != 0 && day > snap_.day) {
    const uint32_t finished = (uint32_t)(todayMs_ / 1000ULL);
    if (day == snap_.day + 1) {
      snap_.yesterdaySec = finished;
      snap_.streak = finished >= goalSec_ ? snap_.streak + 1 : 0;
    } else {  // skipped one or more whole days (device was off)
      snap_.yesterdaySec = 0;
      snap_.streak = 0;
    }
    todayMs_ = 0;
  } else if (snap_.day != 0 && day < snap_.day) {
    // Clock went backwards (bad NTP / manual change): start the day fresh
    // but keep the streak.
    todayMs_ = 0;
  }
  snap_.day = day;
  // Time counted while the clock was unknown belongs to the current day.
  todayMs_ += pendingMs_;
  pendingMs_ = 0;
}

void DayTracker::tick(uint32_t nowMs, bool docked, int32_t day) {
  if (!started_) {
    started_ = true;
    lastMs_ = nowMs;
  }
  const uint32_t delta = nowMs - lastMs_;  // wraps safely
  lastMs_ = nowMs;

  // Credit the elapsed slice to the day it belongs to *before* rolling over,
  // so the last tick before midnight lands in the old day.
  if (counting_ && docked) credit(delta);

  if (day != 0 && day != snap_.day) rollTo(day);

  if (docked && !docked_) {
    dockedSince_ = nowMs;
  }
  docked_ = docked;

  if (!docked) {
    counting_ = false;
  } else if (!counting_ && (uint32_t)(nowMs - dockedSince_) >= minDockMs_) {
    counting_ = true;
    credit(nowMs - dockedSince_);  // back-credit the settling time
  }
}

bool DayTracker::mergeRemote(const Snapshot& r) {
  if (r.day == 0) return false;
  bool changed = false;
  if (snap_.day == 0 || r.day > snap_.day) {
    // Peer knows a newer day than we do: roll forward, then merge below.
    rollTo(r.day);
    changed = true;
  }
  if (r.day != snap_.day) return changed;  // peer is stale, ignore
  if ((uint64_t)r.todayMs > todayMs_) {
    todayMs_ = r.todayMs;
    changed = true;
  }
  if (r.yesterdaySec > snap_.yesterdaySec) { snap_.yesterdaySec = r.yesterdaySec; changed = true; }
  if (r.streak > snap_.streak) { snap_.streak = r.streak; changed = true; }
  return changed;
}

Snapshot DayTracker::snapshot() const {
  Snapshot s = snap_;
  s.todayMs = (uint32_t)todayMs_;
  return s;
}

}  // namespace dock
