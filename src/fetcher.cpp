#include "fetcher.h"
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <atomic>
#include <cstring>
#include <mutex>
#include "net.h"
#include "provider.h"

constexpr int PER_STOP = 20;
Departure scratch[SCRATCH];

struct Cache {
  Departure deps[PER_STOP];
  int count;
  int limit;   // see nextLimit()
  Secs loaded;  // 0 = never
};
static std::mutex lock;  // guards everything here
static Settings cfg;
static Cache cache[MAX_STOPS];
static uint32_t generation = 0;
static std::atomic<bool> paused(false), loading(false);
static bool kicked = true, screenOff = false, ever = false;

static bool sameSource(const Settings& a, const Settings& b) {
  if (strcmp(a.provider, b.provider) || a.count != b.count) return false;
  for (int i = 0; i < a.count; i++)
    if (!sameChoice(a.stops[i], b.stops[i])) return false;
  return true;
}

void fetcherConfigure(const Settings& s) {
  std::lock_guard<std::mutex> l(lock);
  if (sameSource(cfg, s) && generation) {
    for (int i = 0; i < s.count; i++) kicked |= s.stops[i].walk != cfg.stops[i].walk;  // needs other departures, the old ones still help
    cfg = s;
    return;
  }
  cfg = s;
  for (Cache& c : cache) c.count = 0, c.limit = LIMIT_START, c.loaded = 0;
  generation++;
  kicked = true;
}

void fetcherPause(bool on) { paused = on; }
bool fetcherLoading() { return loading; }

void fetcherNow() {
  std::lock_guard<std::mutex> l(lock);
  kicked = true;
}

void fetcherScreen(bool off) {
  std::lock_guard<std::mutex> l(lock);
  if (screenOff && !off) kicked = true;
  screenOff = off;
}

bool fetcherEver() {
  std::lock_guard<std::mutex> l(lock);
  return ever;
}

// true if every stop answered
static bool loadAll(const Settings& s, uint32_t gen, int want) {
  static Departure buf[PER_STOP];
  bool ok = true;
  for (int i = 0; i < s.count; i++) {
    if (!stopActive(s.stops[i])) continue;
    int limit, seen = 0, reachable = 0;
    {
      std::lock_guard<std::mutex> l(lock);
      if (gen != generation) return true;  // changed meanwhile: the next round starts right away
      limit = cache[i].limit;
    }
    const uint32_t t = millis();
    const Secs from = time(nullptr) + s.stops[i].walk * 60;
    const int got = providerBoard(providerById(s.provider), s.stops[i].lid, wantedAt(s.stops[i]), limit, seen, buf, PER_STOP, from);
    Serial.printf("stop %d: %d of %d in %u ms\n", i, got, seen, unsigned(millis() - t));
    std::lock_guard<std::mutex> l(lock);
    if (gen != generation) return true;
    if (got < 0) {
      ok = false;  // keep that stop's previous departures
      continue;
    }
    Cache& c = cache[i];
    memcpy(c.deps, buf, sizeof(Departure) * got);
    c.count = got;
    for (int k = 0; k < got; k++) reachable += effective(buf[k]) >= from;
    c.loaded = time(nullptr);
    c.limit = nextLimit(limit, seen, reachable, want);
    if (c.limit > limit) kicked = true;  // too few hits: look further ahead right away
    ever = true;
  }
  return ok;
}

static void run(void*) {
  static Settings s;  // static: too large for the stack
  int failures = 0, wait = 0;
  uint32_t last = 0;
  for (;; delay(100)) {
    if (paused) continue;
    uint32_t gen;
    {
      std::lock_guard<std::mutex> l(lock);
      if (WiFi.status() != WL_CONNECTED || !generation || time(nullptr) < 1735689600) continue;  // clock not set yet
      if (!kicked && millis() - last < uint32_t(wait) * 1000) continue;
      if (kicked) failures = 0;
      kicked = false;
      s = cfg;
      gen = generation;
    }
    last = millis();
    loading = true;
    failures = loadAll(s, gen, min(s.look.rows * 2, PER_STOP)) ? 0 : failures + 1;
    loading = false;
    int stops = 0;
    Secs next = 3600;
    std::lock_guard<std::mutex> l(lock);
    for (int i = 0; i < s.count; i++) {
      stops += stopActive(s.stops[i]);
      for (int k = 0; k < cache[i].count; k++) {
        const Secs left = effective(cache[i].deps[k]) - time(nullptr);
        if (left > 0 && left < next) next = left;
      }
    }
    wait = pollSeconds(next, stops, failures, screenOff);
    Serial.printf("next in %d s, failures=%d heap=%u stack=%u\n", wait, failures, freeHeap(),
                  unsigned(uxTaskGetStackHighWaterMark(nullptr)));
  }
}

void fetcherBegin() {
  for (Cache& c : cache) c.limit = LIMIT_START;
  xTaskCreatePinnedToCore(run, "fetch", 12288, nullptr, 1, nullptr, 1);  // on core 0 a long TLS handshake could trip the idle watchdog. It shares core 1 with the main loop, which goes first
}

int fetcherBoard(const Settings& s, Secs now, Departure* out, int max, BoardStatus& status) {
  std::lock_guard<std::mutex> l(lock);
  int n = 0;
  bool any = false, old = false;
  for (int i = 0; i < s.count; i++) {
    if (!stopActive(s.stops[i])) continue;
    const Cache* c = nullptr;
    for (int k = 0; k < cfg.count && !strcmp(cfg.provider, s.provider); k++)
      if (!strcmp(cfg.stops[k].lid, s.stops[i].lid)) c = &cache[k];
    if (!c || !c->loaded) {
      old = true;
      continue;
    }
    any = true;
    old |= now - c->loaded > (screenOff ? 700 : 120);  // a single failed attempt is no reason to worry anyone
    for (int k = 0; k < c->count && n < max; k++) {
      if (!isWanted(c->deps[k], wantedAt(s.stops[i]))) continue;
      out[n] = c->deps[k];
      out[n].stop = i;
      shortenDest(out[n++].dest, s.stops[i].name, s);
    }
  }
  sortDepartures(out, n);
  status = WiFi.status() != WL_CONNECTED ? BoardStatus::OFFLINE : !any ? BoardStatus::NO_DATA : old ? BoardStatus::STALE : BoardStatus::OK;
  return n;
}
