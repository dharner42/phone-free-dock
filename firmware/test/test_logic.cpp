// Native unit tests for dock_logic. Build & run on any PC:
//   g++ -std=c++17 -I../PhoneDock test_logic.cpp ../PhoneDock/dock_logic.cpp -o t && ./t
#include <cstdio>
#include <cstdlib>
#include "dock_logic.h"

using namespace dock;

static int fails = 0;
#define CHECK_NEAR(a, b, tol) do { long long _a = (long long)(a), _b = (long long)(b); \
  if (_a < _b - (tol) || _a > _b + (tol)) { std::printf("FAIL %s:%d  %s == %lld, expected %lld +/- %d\n", __FILE__, __LINE__, #a, _a, _b, (int)(tol)); fails++; } } while (0)
#define CHECK_EQ(a, b) do { long long _a = (long long)(a), _b = (long long)(b); \
  if (_a != _b) { std::printf("FAIL %s:%d  %s == %lld, expected %lld\n", __FILE__, __LINE__, #a, _a, _b); fails++; } } while (0)

// Simulate `seconds` of ticks at 100 ms.
static uint32_t run(DayTracker& t, uint32_t now, uint32_t seconds, bool docked, int32_t day) {
  for (uint32_t i = 0; i < seconds * 10; i++) { now += 100; t.tick(now, docked, day); }
  return now;
}

int main() {
  const int32_t D = daysFromCivil(2026, 12, 15);
  CHECK_EQ(daysFromCivil(1970, 1, 1), 0);
  CHECK_EQ(daysFromCivil(2000, 3, 1) - daysFromCivil(2000, 2, 28), 2);  // leap year
  CHECK_EQ(daysFromCivil(2027, 1, 1) - daysFromCivil(2026, 12, 31), 1);

  {  // basic accumulation + 3 s settle with back-credit
    DayTracker t(3600);
    uint32_t now = 1000;
    t.tick(now, false, D);
    now = run(t, now, 10, false, D);
    CHECK_NEAR(t.snapshot().todaySec(), 0, 1);
    now = run(t, now, 2, true, D);              // < 3 s: not yet counting
    CHECK_EQ(t.counting(), false);
    CHECK_NEAR(t.snapshot().todaySec(), 0, 1);
    now = run(t, now, 60, true, D);
    CHECK_EQ(t.counting(), true);
    CHECK_NEAR(t.snapshot().todaySec(), 62, 1);        // includes back-credited settle time
    now = run(t, now, 30, false, D);            // undocked: stops
    CHECK_NEAR(t.snapshot().todaySec(), 62, 1);
  }
  {  // short bump (< 3 s) never counts
    DayTracker t(3600);
    uint32_t now = 0;
    now = run(t, now, 1, true, D);
    now = run(t, now, 5, false, D);
    CHECK_NEAR(t.snapshot().todaySec(), 0, 1);
  }
  {  // midnight reset, yesterday + streak
    DayTracker t(100);                          // goal: 100 s
    uint32_t now = 0;
    now = run(t, now, 150, true, D);
    CHECK_NEAR(t.snapshot().todaySec(), 150, 1);
    now = run(t, now, 20, true, D + 1);         // phone stays docked across midnight
    Snapshot s = t.snapshot();
    CHECK_EQ(s.day, D + 1);
    CHECK_NEAR(s.yesterdaySec, 150, 1);
    CHECK_EQ(s.streak, 1);
    CHECK_NEAR(s.todaySec(), 20, 1);                   // new day started from zero
    now = run(t, now, 1, false, D + 2);         // day D+1 missed goal
    CHECK_EQ(t.snapshot().streak, 0);
    CHECK_NEAR(t.snapshot().yesterdaySec, 20, 1);
    now = run(t, now, 1, false, D + 5);         // device off for days
    CHECK_NEAR(t.snapshot().yesterdaySec, 0, 1);
  }
  {  // time before NTP sync is held as pending, then credited
    DayTracker t(3600);
    uint32_t now = 0;
    now = run(t, now, 40, true, 0);
    CHECK_NEAR(t.pendingMs() / 1000, 40, 1);
    now = run(t, now, 10, true, D);
    CHECK_EQ(t.pendingMs(), 0);
    CHECK_NEAR(t.snapshot().todaySec(), 50, 1);
  }
  {  // restore after power loss (same day)
    DayTracker t(3600);
    Snapshot s; s.day = D; s.todayMs = 500000; s.streak = 4;
    t.restore(s);
    run(t, 0, 10, true, D);
    CHECK_NEAR(t.snapshot().todaySec(), 510, 1);
    CHECK_EQ(t.snapshot().streak, 4);
  }
  {  // multi-dock: phone moves from dock A to dock B; shared total = union
    DayTracker a(3600), b(3600);
    uint32_t now = 0;
    for (int i = 0; i < 600; i++) {           // 60 s docked at A
      now += 100; a.tick(now, true, D); b.tick(now, false, D);
      if (i % 50 == 0) { b.mergeRemote(a.snapshot()); a.mergeRemote(b.snapshot()); }
    }
    b.mergeRemote(a.snapshot());                // A broadcasts on undock
    for (int i = 0; i < 300; i++) {           // 30 s docked at B
      now += 100; a.tick(now, false, D); b.tick(now, true, D);
      if (i % 50 == 0) { a.mergeRemote(b.snapshot()); b.mergeRemote(a.snapshot()); }
    }
    a.mergeRemote(b.snapshot());
    CHECK_NEAR(a.snapshot().todaySec(), 90, 1);
    CHECK_NEAR(b.snapshot().todaySec(), 90, 1);
  }
  {  // stale peer from yesterday is ignored; newer-day peer rolls us forward
    DayTracker t(3600);
    uint32_t now = run(t, 0, 20, true, D);
    Snapshot old; old.day = D - 1; old.todayMs = 9999000;
    CHECK_EQ(t.mergeRemote(old), false);
    CHECK_NEAR(t.snapshot().todaySec(), 20, 1);
    Snapshot nw; nw.day = D + 1; nw.todayMs = 5000;
    t.mergeRemote(nw);
    CHECK_EQ(t.snapshot().day, D + 1);
    CHECK_NEAR(t.snapshot().todaySec(), 5, 1);
    CHECK_NEAR(t.snapshot().yesterdaySec, 20, 1);
    (void)now;
  }
  {  // debouncer
    Debouncer d(50);
    CHECK_EQ(d.update(true, 0), false);
    CHECK_EQ(d.update(false, 10), false);
    CHECK_EQ(d.update(true, 20), false);
    CHECK_EQ(d.update(true, 60), false);
    CHECK_EQ(d.update(true, 71), true);
  }

  if (fails) { std::printf("%d check(s) failed\n", fails); return 1; }
  std::printf("All tests passed\n");
  return 0;
}
