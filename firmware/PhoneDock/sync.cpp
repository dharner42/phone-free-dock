// sync.cpp - see sync.h
//
// Every dock broadcasts a small packet to the LAN every SYNC_INTERVAL_MS and
// whenever its state changes. Each dock keeps the *shared* daily total:
//   - only the dock holding the phone adds time,
//   - every dock adopts max(local, remote) for the same day.
// So the house-wide total is "time the phone spent in ANY dock", never a
// double-count, with no hub or server.
#include "sync.h"
#include "config.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <string.h>

namespace dsync {
namespace {

constexpr uint32_t kMagic = 0x31444650;  // "PFD1"
constexpr int kMaxPeers = 8;

struct __attribute__((packed)) Packet {
  uint32_t magic;
  uint32_t dockId;
  int32_t day;
  uint32_t todayMs;
  uint32_t yesterdaySec;
  uint16_t streak;
  uint8_t docked;
  char name[16];
};

struct Peer {
  uint32_t id = 0;
  uint32_t lastSeen = 0;
  bool docked = false;
  char name[16] = {0};
};

WiFiUDP udp;
bool started = false;
uint32_t myId = 0;
char myName[16];
uint32_t lastSend = 0;
Peer peers[kMaxPeers];
PeerStatus st;

void send(const dock::Snapshot& s, bool docked) {
  Packet p{};
  p.magic = kMagic;
  p.dockId = myId;
  p.day = s.day;
  p.todayMs = s.todayMs;
  p.yesterdaySec = s.yesterdaySec;
  p.streak = s.streak;
  p.docked = docked ? 1 : 0;
  memcpy(p.name, myName, sizeof(p.name));
  udp.beginPacket(IPAddress(255, 255, 255, 255), SYNC_UDP_PORT);
  udp.write(reinterpret_cast<const uint8_t*>(&p), sizeof(p));
  udp.endPacket();
}

Peer* peerFor(uint32_t id, uint32_t nowMs) {
  Peer* oldest = &peers[0];
  for (auto& p : peers) {
    if (p.id == id) return &p;
    if (p.lastSeen < oldest->lastSeen) oldest = &p;
  }
  for (auto& p : peers)
    if (p.id == 0 || (uint32_t)(nowMs - p.lastSeen) > PEER_TIMEOUT_MS) { p = Peer{}; p.id = id; return &p; }
  *oldest = Peer{};
  oldest->id = id;
  return oldest;
}

}  // namespace

void begin(const char* dockName) {
  uint64_t mac = ESP.getEfuseMac();
  myId = (uint32_t)(mac ^ (mac >> 32));
  strncpy(myName, dockName, sizeof(myName) - 1);
  myName[sizeof(myName) - 1] = 0;
}

bool loop(dock::DayTracker& tracker, bool dockedHere, bool changed, uint32_t nowMs) {
  if (WiFi.status() != WL_CONNECTED) {
    started = false;
    st = PeerStatus{};
    return false;
  }
  if (!started) {
    udp.begin(SYNC_UDP_PORT);
    started = true;
    changed = true;  // announce ourselves right away
  }

  bool merged = false;
  int size;
  while ((size = udp.parsePacket()) > 0) {
    Packet p;
    if (size != (int)sizeof(p)) { udp.clear(); continue; }
    udp.read(reinterpret_cast<uint8_t*>(&p), sizeof(p));
    if (p.magic != kMagic || p.dockId == myId) continue;

    Peer* peer = peerFor(p.dockId, nowMs);
    peer->lastSeen = nowMs;
    peer->docked = p.docked;
    memcpy(peer->name, p.name, sizeof(peer->name));
    peer->name[sizeof(peer->name) - 1] = 0;

    dock::Snapshot r;
    r.day = p.day;
    r.todayMs = p.todayMs;
    r.yesterdaySec = p.yesterdaySec;
    r.streak = p.streak;
    merged |= tracker.mergeRemote(r);
  }

  // Refresh the "phone is elsewhere" summary.
  st = PeerStatus{};
  for (auto& p : peers) {
    if (p.id == 0 || (uint32_t)(nowMs - p.lastSeen) > PEER_TIMEOUT_MS) continue;
    st.peers++;
    if (p.docked && !dockedHere) {
      st.phoneElsewhere = true;
      memcpy(st.where, p.name, sizeof(st.where));
    }
  }

  if (changed || (uint32_t)(nowMs - lastSend) >= SYNC_INTERVAL_MS) {
    send(tracker.snapshot(), dockedHere);
    lastSend = nowMs;
  }
  return merged;
}

const PeerStatus& status() { return st; }

}  // namespace dsync
