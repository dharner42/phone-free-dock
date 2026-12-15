// =====================================================================
//  Phone-Free Dock - firmware
//  Counts how long your phone sits in the wall dock each day.
//  Resets at local midnight, keeps yesterday's total and a goal streak.
//  Version 2 (MULTI_DOCK=1): docks on the same Wi-Fi share one total.
//
//  Board: ESP32-C3 SuperMini or classic ESP32 DevKit (see config.h)
//  Libraries: Adafruit SSD1306, Adafruit GFX, WiFiManager (tzapu)
// =====================================================================
#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <time.h>

#include "config.h"
#include "display.h"
#include "dock_logic.h"
#if MULTI_DOCK
#include "sync.h"
#endif

static dock::Debouncer debounce(DEBOUNCE_MS);
static dock::DayTracker tracker(DAILY_GOAL_SEC, MIN_DOCK_MS);
static Preferences prefs;
static WiFiManager wm;

static uint32_t lastTick = 0, lastSave = 0, lastActivity = 0;
static bool lastDocked = false, lastCounting = false;
static dock::Snapshot lastSaved;

// ---------- clock ----------
// Returns the local day key, or 0 while the time is not yet known.
static int32_t localDay(struct tm* out) {
  time_t now = time(nullptr);
  if (now < 1700000000) return 0;  // before NTP sync the RTC reads ~1970
  localtime_r(&now, out);
  return dock::daysFromCivil(out->tm_year + 1900, out->tm_mon + 1, out->tm_mday);
}

// ---------- persistence ----------
static void save(bool force) {
  dock::Snapshot s = tracker.snapshot();
  if (!force && s.day == lastSaved.day && s.todayMs / 1000 == lastSaved.todayMs / 1000 &&
      s.streak == lastSaved.streak)
    return;
  prefs.putInt("day", s.day);
  prefs.putUInt("todayMs", s.todayMs);
  prefs.putUInt("ydaySec", s.yesterdaySec);
  prefs.putUShort("streak", s.streak);
  lastSaved = s;
}

static void load() {
  dock::Snapshot s;
  s.day = prefs.getInt("day", 0);
  s.todayMs = prefs.getUInt("todayMs", 0);
  s.yesterdaySec = prefs.getUInt("ydaySec", 0);
  s.streak = prefs.getUShort("streak", 0);
  tracker.restore(s);
  lastSaved = s;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_SWITCH, INPUT_PULLUP);

  ui::begin();
  prefs.begin("phonedock", false);
  load();

  // Wi-Fi: on first boot (or if the saved network is gone) the dock opens an
  // access point called "PhoneDock-Setup". Join it from your phone and pick
  // your home network. Non-blocking, so the timer keeps working meanwhile.
  WiFi.mode(WIFI_STA);
  wm.setConfigPortalBlocking(false);
  wm.setConfigPortalTimeout(0);
  wm.setHostname("phonedock");
  wm.autoConnect("PhoneDock-Setup");

  configTzTime(TZ_INFO, NTP_SERVER_1, NTP_SERVER_2);

#if MULTI_DOCK
  dsync::begin(DOCK_NAME);
#endif
  lastActivity = millis();
  Serial.println("Phone-Free Dock started");
}

void loop() {
  wm.process();
  const uint32_t now = millis();

  // Phone present = switch closed = pin pulled LOW.
  const bool docked = debounce.update(digitalRead(PIN_SWITCH) == LOW, now);

  if ((uint32_t)(now - lastTick) < 100) return;
  lastTick = now;

  struct tm lt {};
  const int32_t day = localDay(&lt);
  const int32_t prevDay = tracker.snapshot().day;
  tracker.tick(now, docked, day);

  const bool counting = tracker.counting();
  const bool changed = docked != lastDocked || counting != lastCounting || tracker.snapshot().day != prevDay;
  if (changed) {
    lastActivity = now;
    Serial.printf("docked=%d counting=%d today=%lus\n", docked, counting,
                  (unsigned long)tracker.snapshot().todaySec());
  }
  // Save on undock and on day change; otherwise once a minute.
  if ((lastDocked && !docked) || tracker.snapshot().day != prevDay) save(true);
  else if ((uint32_t)(now - lastSave) >= SAVE_INTERVAL_MS) { save(false); lastSave = now; }
  lastDocked = docked;
  lastCounting = counting;

  const char* elsewhere = nullptr;
  uint8_t peers = 0;
#if MULTI_DOCK
  dsync::loop(tracker, counting, changed, now);
  const dsync::PeerStatus& ps = dsync::status();
  if (ps.phoneElsewhere) elsewhere = ps.where;
  peers = ps.peers;
#endif

  // ---- screen: bright after any change, then dim; off at night ----
  const bool recent = (uint32_t)(now - lastActivity) < DIM_AFTER_MS;
  const bool night = day != 0 && NIGHT_OFF_START != NIGHT_OFF_END &&
                     (NIGHT_OFF_START > NIGHT_OFF_END
                          ? (lt.tm_hour >= NIGHT_OFF_START || lt.tm_hour < NIGHT_OFF_END)
                          : (lt.tm_hour >= NIGHT_OFF_START && lt.tm_hour < NIGHT_OFF_END));
  ui::setPower(recent || !night);
  ui::setDim(!recent);

  static uint32_t lastDraw = 0;
  if (changed || (uint32_t)(now - lastDraw) >= 250) {
    lastDraw = now;
    const dock::Snapshot s = tracker.snapshot();
    ui::View v{};
    v.todaySec = s.todaySec();
    v.yesterdaySec = s.yesterdaySec;
    v.goalSec = tracker.goalSec();
    v.streak = s.streak;
    v.goalMet = tracker.goalMet();
    v.dockedHere = docked;
    v.counting = counting;
    v.clockKnown = day != 0;
    v.wifiConnected = WiFi.status() == WL_CONNECTED;
    v.setupPortal = wm.getConfigPortalActive();
    v.elsewhere = elsewhere;
    v.peers = peers;
    ui::draw(v);
  }
}
