#include "board.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include "vehicles.h"

int goneAfter(const Settings& s) { return s.look.train ? GONE_AFTER - CAR_LEAD : GONE_AFTER; }

static uint32_t keyOf(const Departure& d, const char* dest) {
  char when[24];
  snprintf(when, sizeof when, "%d|%ld", d.stop, long(d.plan));
  return hashText(dest, hashText(d.line, hashText(when)));
}

static void fillRow(BoardRow& r, const Departure& d, const Settings& s, int walk, Secs now) {
  r.key = keyOf(d, d.dest);
  r.car = carFor(s, d.line, d.kind, d.op);
  r.kind = d.kind;
  const Secs left = effective(d) - now;
  copyStr(r.line, d.line, sizeof r.line);
  copyStr(r.dest, d.dest, sizeof r.dest);
  r.stop = d.stop;
  if (d.real >= 0) r.flags |= ROW_LIVE;
  if (d.cancelled) {
    r.flags |= ROW_CANCELLED;
    copyStr(r.mins, "fällt aus", sizeof r.mins);
    return;
  }
  if (walk) {
    const Secs spare = left - walk * 60;
    if (spare < 0) r.flags |= ROW_MISSED;
    else if (spare < GO_WINDOW) r.flags |= ROW_GO;
  }
  if (left < 60) {
    copyStr(r.mins, "jetzt", sizeof r.mins);
  } else if (left < 3600) {
    snprintf(r.mins, sizeof r.mins, "%d", int(left / 60));
  } else {
    const LocalTime t = berlinLocal(effective(d));
    snprintf(r.mins, sizeof r.mins, "%02d:%02d", t.hour % 24, t.minute % 60);
  }
  if (delayMin(d) > 0) snprintf(r.mark, sizeof r.mark, "+%d", std::min(delayMin(d), 999));
}

static int walkTo(const Departure& d, const Settings& s) { return d.stop < s.count ? s.stops[d.stop].walk : 0; }
static bool isMissed(const Departure& d, const Settings& s, Secs now) {
  const Secs left = effective(d) - now;
  return left >= -goneAfter(s) && walkTo(d, s) && left < walkTo(d, s) * 60;
}

static int rowsOf(const Settings& s) { return std::min<int>(s.look.rows, MAX_ROWS); }

// calls f for all departures that belong on the board, on any page
template <class F>
static void eachComing(const Departure* deps, int n, const Settings& s, Secs now, F f) {
  // with a long walk the missed ones would fill the board: only the latest of them stay
  int missed = 0;
  for (int i = 0; i < n; i++) missed += isMissed(deps[i], s, now);
  int hidden = s.look.showMissed ? missed - std::max(rowsOf(s) / 3, 1) : missed;
  for (int i = 0; i < n; i++) {
    if (effective(deps[i]) - now < -goneAfter(s)) continue;
    if (isMissed(deps[i], s, now) && hidden-- > 0) continue;
    f(deps[i]);
  }
}

int fillRows(Board& b, const Departure* deps, int n, const Settings& s, Secs now, int page) {
  const int rows = rowsOf(s), skip = page * rows;
  int total = 0;
  b.n = 0;
  eachComing(deps, n, s, now, [&](const Departure& d) {
    if (total++ < skip || b.n >= rows) return;
    BoardRow& r = b.rows[b.n++];
    memset(&r, 0, sizeof r);
    fillRow(r, d, s, walkTo(d, s), now);
    for (int k = 0; k < b.n - 1; k++)
      if (b.rows[k].key == r.key) r.key++, k = -1;  // the same trip twice
  });
  return total;
}

int rowOf(const Board& b, uint32_t key) {
  for (int i = 0; i < b.n; i++)
    if (b.rows[i].key == key) return i;
  return -1;
}

static bool isRow(const BoardRow& r, uint32_t key) { return r.key - key < MAX_ROWS; }  // see "the same trip twice"

int leavingRow(const Board& a, const Board& b, const Upcoming& up, const Settings& s, int start) {
  if (a.page || b.page) return -1;
  int gone = 0;
  for (int i = 0; i < a.n; i++) gone += rowOf(b, a.rows[i].key) < 0;
  if (gone > 2 && gone == a.n) return -1;  // the timetable changed
  for (int i = start; i < a.n; i++) {
    const BoardRow& r = a.rows[i];
    if (r.flags & ROW_CANCELLED || rowOf(b, r.key) >= 0) continue;
    bool comes = false, known = false;
    eachComing(up.deps, up.n, s, up.now, [&](const Departure& d) {
      const uint32_t key = keyOf(d, d.dest);
      comes |= isRow(r, key) || (isRow(r, keyOf(d, r.dest)) && rowOf(a, key) < 0);  // further down now, or with a new destination
    });
    if (comes) continue;
    for (int k = 0; k < up.n; k++) known |= isRow(r, keyOf(up.deps[k], up.deps[k].dest));
    // The network no longer lists it: it left early if it was due, or if later ones of its stop are still there.
    known |= !strcmp(r.mins, "jetzt") || r.flags & (ROW_GO | ROW_MISSED);
    for (int k = i + 1; k < a.n; k++) known |= a.rows[k].stop == r.stop && rowOf(b, a.rows[k].key) >= 0;
    if (known) return i;
  }
  return -1;
}

void dropRow(Board& b, int row) {
  if (row < 0 || row >= b.n) return;
  b.n--;
  memmove(b.rows + row, b.rows + row + 1, (b.n - row) * sizeof b.rows[0]);
  memset(b.rows + b.n, 0, sizeof b.rows[0]);
}

void shortenDest(char* dest, const char* stopName, const Settings& s) {
  const char* comma = strstr(stopName, ", ");
  if (s.look.shortCity && comma) {
    char city[sizeof(Stop::name)];
    copyStr(city, stopName, std::min<size_t>(comma - stopName + 1, sizeof city));
    hideWords(dest, city);
  }
  hideWords(dest, s.hide);
}

void fillTitle(Board& b, const Settings& s, const LocalTime& t) {
  snprintf(b.clock, sizeof b.clock, "%02d:%02d", t.hour % 24, t.minute % 60);
  b.festive = s.look.festive && t.month == 12 && t.day >= 24 && t.day <= 26;
  const Stop* only = nullptr;
  int active = 0;
  for (int i = 0; i < s.count; i++)
    if (stopActive(s.stops[i])) only = &s.stops[i], active++;
  if (*s.look.title) {
    copyStr(b.title, s.look.title, sizeof b.title);
  } else if (active == 1) {
    const char* comma = strstr(only->name, ", ");  // "Karlsruhe, Marktplatz": the city is no news at home
    copyStr(b.title, comma ? comma + 2 : only->name, sizeof b.title);
    char* bracket = strstr(b.title, " (");  // "S+U Alexanderplatz Bhf (Berlin)"
    if (bracket && b.title[strlen(b.title) - 1] == ')') *bracket = 0;
  } else {
    copyStr(b.title, "Abfahrten", sizeof b.title);
  }
}

int pollSeconds(Secs untilNext, int stops, int failures, bool screenOff) {
  if (screenOff) return 300;
  int s = std::max(untilNext <= 15 * 60 ? 15 : 30, 8 * stops);
  for (int i = 0; i < failures && s < 240; i++) s *= 2;  // a server that refuses gets time to recover
  return std::min(s, 240);
}

int nextLimit(int limit, int seen, int hits, int want) {
  if (hits < want && seen >= limit) return std::min(limit * 2, LIMIT_MAX);
  if (hits >= want * 3 / 2 + 2) return std::max(limit * 2 / 3, LIMIT_MIN);
  return limit;
}
