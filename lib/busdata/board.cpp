#include "board.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include "vehicles.h"

int goneAfter(const Settings& s) { return s.look.train ? GONE_AFTER - CAR_LEAD : GONE_AFTER; }

static void fillRow(BoardRow& r, const Departure& d, const Settings& s, int walk, Secs now) {
  char when[24];
  snprintf(when, sizeof when, "%d|%ld", d.stop, long(d.plan));
  r.key = hashText(d.dest, hashText(d.line, hashText(when)));
  r.car = carFor(s, d.line, d.kind, d.op);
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

int fillRows(Board& b, const Departure* deps, int n, const Settings& s, Secs now, int page) {
  const int rows = std::min<int>(s.look.rows, MAX_ROWS), skip = page * rows;
  // with a long walk the missed ones would fill the board: only the latest of them stay
  int total = 0, missed = 0;
  for (int i = 0; i < n; i++) missed += isMissed(deps[i], s, now);
  int hidden = s.look.showMissed ? missed - std::max(rows / 3, 1) : missed;
  b.n = 0;
  for (int i = 0; i < n; i++) {
    const Departure& d = deps[i];
    const Secs left = effective(d) - now;
    if (left < -goneAfter(s)) continue;
    if (isMissed(d, s, now) && hidden-- > 0) continue;
    if (total++ < skip || b.n >= rows) continue;
    BoardRow& r = b.rows[b.n++];
    memset(&r, 0, sizeof r);
    fillRow(r, d, s, walkTo(d, s), now);
    for (int k = 0; k < b.n - 1; k++)
      if (b.rows[k].key == r.key) r.key++, k = -1;  // the same trip twice
  }
  return total;
}

int rowOf(const Board& b, uint32_t key) {
  for (int i = 0; i < b.n; i++)
    if (b.rows[i].key == key) return i;
  return -1;
}

bool takenAway(const Board& a, const Board& b) {
  if (a.page || b.page || !a.n || rowOf(b, a.rows[0].key) >= 0) return false;
  const BoardRow& r = a.rows[0];
  if (r.flags & ROW_CANCELLED) return false;
  int gone = 0;
  for (int i = 0; i < a.n; i++) gone += rowOf(b, a.rows[i].key) < 0;
  return (gone <= 2 || gone < a.n) && (!strcmp(r.mins, "jetzt") || r.flags & (ROW_GO | ROW_MISSED));  // else the timetable changed
}

void dropFirst(Board& b) {
  if (!b.n) return;
  b.n--;
  memmove(b.rows, b.rows + 1, b.n * sizeof b.rows[0]);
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
