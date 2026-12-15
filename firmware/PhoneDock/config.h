// config.h - edit these to suit your home / board
#pragma once

// ---------- Identity (shown on other docks in multi-dock mode) ----------
#define DOCK_NAME        "Kitchen"        // max 15 chars

// ---------- Version 2: multi-dock sync over home Wi-Fi ----------
// 0 = standalone dock (v1).  1 = share one daily total with every other
// dock on the same Wi-Fi network (v2). Same firmware either way.
#define MULTI_DOCK       1
#define SYNC_UDP_PORT    4210
#define SYNC_INTERVAL_MS 5000
#define PEER_TIMEOUT_MS  15000

// ---------- Time ----------
// POSIX TZ string. Examples:
//   US Eastern  "EST5EDT,M3.2.0,M11.1.0"     US Central "CST6CDT,M3.2.0,M11.1.0"
//   US Mountain "MST7MDT,M3.2.0,M11.1.0"     US Pacific "PST8PDT,M3.2.0,M11.1.0"
//   UK "GMT0BST,M3.5.0/1,M10.5.0"            Central EU "CET-1CEST,M3.5.0,M10.5.0/3"
#define TZ_INFO          "EST5EDT,M3.2.0,M11.1.0"
#define NTP_SERVER_1     "pool.ntp.org"
#define NTP_SERVER_2     "time.nist.gov"

// ---------- Game rules ----------
#define DAILY_GOAL_SEC   (4UL * 3600UL)   // goal for the streak: 4 hours docked
#define MIN_DOCK_MS      3000             // ignore bumps shorter than this
#define DEBOUNCE_MS      50

// ---------- Display ----------
#define OLED_I2C_ADDR    0x3C
#define DIM_AFTER_MS     30000            // dim the OLED after 30 s with no change
#define NIGHT_OFF_START  23               // screen fully off 23:00-06:59 (set both to 0 to disable)
#define NIGHT_OFF_END    7

// ---------- Persistence ----------
#define SAVE_INTERVAL_MS 60000

// ---------- Pins ----------
#if defined(CONFIG_IDF_TARGET_ESP32C3)
  // ESP32-C3 SuperMini
  #define PIN_SWITCH 4
  #define PIN_SDA    5
  #define PIN_SCL    6
#else
  // Classic ESP32 DevKit (ESP32-WROOM-32)
  #define PIN_SWITCH 27
  #define PIN_SDA    21
  #define PIN_SCL    22
#endif
// Switch wiring: COM -> GND, NO -> PIN_SWITCH (internal pull-up).
// Pressed (phone present) reads LOW.
