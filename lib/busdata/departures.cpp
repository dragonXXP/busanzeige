#include "departures.h"
#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <cstring>
#include <strings.h>
#include <vector>
#include "vehicles.h"

void copyStr(char* dst, const char* src, size_t size) {
  if (!size) return;
  size_t n = src ? strlen(src) : 0;
  if (n >= size) {
    n = size - 1;
    while (n > 0 && (static_cast<unsigned char>(src[n]) & 0xC0) == 0x80) n--;  // don't split a UTF-8 char
  }
  if (n) memcpy(dst, src, n);
  dst[n] = 0;
}

static int num(const char* s, int len) {
  int v = 0;
  for (int i = 0; i < len; i++) v = v * 10 + (s[i] - '0');
  return v;
}

Secs hafasSecs(const char* date, const char* t) {
  int dayOff = 0;
  if (strlen(t) == 8) {
    dayOff = num(t, 2);
    t += 2;
  }
  // the day offset belongs to the calendar day, so trips after midnight stay right when the clocks change
  return berlinToUtc(num(date, 4), num(date + 4, 2), num(date + 6, 2) + dayOff, num(t, 2), num(t + 2, 2), num(t + 4, 2));
}

// EFA calls the same line "S1" in its line list and "S 1" on departures, so spaces don't count
bool sameLine(const char* a, const char* b, size_t bLen) {
  const char* bEnd = b + bLen;
  for (;; a++, b++) {
    while (*a == ' ') a++;
    while (b < bEnd && *b == ' ') b++;
    if (!*a || b == bEnd) return !*a && b == bEnd;
    if (*a != *b) return false;
  }
}

bool lineAllowed(const char* line, char dir, const char* csv) {
  if (!csv || !*csv) return true;
  for (const char* p = csv; *p;) {
    const char* e = strchr(p, ',');
    size_t tl = e ? size_t(e - p) : strlen(p);
    char want = 0;
    if (tl > 2 && p[tl - 2] == '>') want = p[tl - 1], tl -= 2;
    if (sameLine(line, p, tl) && (!want || !dir || want == dir)) return true;
    if (!e) break;
    p = e + 1;
  }
  return false;
}

bool isWanted(const Departure& d, const Wanted& w) {
  if (!lineAllowed(d.line, d.dir, w.lines)) return false;
  if (!w.trackCount) return true;
  for (int i = 0; i < w.trackCount; i++)
    if (w.tracks[i] == d.track) return true;
  return false;
}

uint32_t hashText(const char* s, uint32_t h) {
  for (; s && *s; s++) h = (h ^ static_cast<unsigned char>(*s)) * 16777619u;
  return h;
}

static const uint32_t NOWHERE = hashText("");
static uint32_t trackAt(uint32_t place, const char* platform) {
  if (place == NOWHERE && !*platform) return 0;
  const uint32_t h = hashText(platform, hashText("|", place));
  return h ? h : 1;
}
uint32_t trackId(const char* place, const char* platform) { return trackAt(hashText(place), platform); }

// The tables that HAFAS departures point into, boiled down: 100 departures come with about 140 products and 100 places.
struct Common {
  struct Product {
    char line[LINE_LEN];
    Kind kind;
    int16_t op;
  };
  std::vector<Product> products;
  std::vector<uint8_t> operators;
  std::vector<uint32_t> places;

  bool read(JsonIn& in) {
    return in.members([&](const char* key) {
      JsonDocument filter;
      if (!strcmp(key, "prodL")) {
        filter["name"] = true;
        filter["oprX"] = true;
        filter["prodCtx"]["catOutL"] = true;
        return in.each(filter, [&](JsonObject o) {
          const char* name = o["name"] | "?";
          if (!strncmp(name, "Bus", 3)) {
            name += 3;
            while (*name == ' ') name++;
          } else if (!strncmp(name, "Fäh ", 5)) {
            name += 5;  // Hamburg: "Fäh 62"; at the pier it is just 62
          }
          Product p;
          copyStr(p.line, name, sizeof p.line);
          p.kind = kindOf(o["prodCtx"]["catOutL"] | "");
          p.op = o["oprX"] | -1;
          products.push_back(p);
        });
      }
      if (!strcmp(key, "opL")) {
        filter["name"] = true;
        return in.each(filter, [&](JsonObject o) { operators.push_back(operatorOf("", o["name"] | "")); });
      }
      if (!strcmp(key, "locL")) {
        filter["extId"] = true;
        return in.each(filter, [&](JsonObject o) { places.push_back(hashText(o["extId"] | "")); });
      }
      return false;
    });
  }
};
template <class T>
static T at(const std::vector<T>& list, int i, T other) { return i >= 0 && size_t(i) < list.size() ? list[i] : other; }

static void journeyFilter(JsonDocument& j) {
  j["prodX"] = true;
  j["dirTxt"] = true;
  j["dirFlg"] = true;
  j["date"] = true;
  j["isCncl"] = true;
  j["stbStop"]["dTimeS"] = true;
  j["stbStop"]["dTimeR"] = true;
  j["stbStop"]["dCncl"] = true;
  j["stbStop"]["locX"] = true;
  j["stbStop"]["dPlatfS"] = true;  // Thuringia
  j["stbStop"]["dPltfS"]["txt"] = true;
}

bool makeRoom(Departure* out, int& n, int max, Secs from) {
  if (n < max) return true;
  for (int i = 0; i < n; i++)
    if (effective(out[i]) < from) {
      std::copy(out + i + 1, out + n, out + i);
      n--;
      return true;
    }
  return false;
}

int readStationBoard(JsonIn& in, const Wanted& want, int& seen, Departure* out, int max, Secs from) {
  Common common;
  seen = 0;
  if (!in.find("common") || !common.read(in)) return -1;  // an error comes without it
  int n = 0;
  if (!in.find("jnyL")) return in.broken() ? -1 : 0;
  JsonDocument filter;
  journeyFilter(filter);
  const bool ok = in.each(filter, [&](JsonObject j) {
    seen++;
    if (!makeRoom(out, n, max, from)) return;
    const char* date = j["date"] | "";
    const char* ts = j["stbStop"]["dTimeS"] | "";
    if (strlen(date) != 8 || (strlen(ts) != 6 && strlen(ts) != 8)) return;
    const Common::Product prod = at(common.products, j["prodX"] | -1, Common::Product{"?", Kind::OTHER, -1});
    Departure& d = out[n];
    copyStr(d.line, prod.line, sizeof d.line);
    const char* flag = j["dirFlg"] | "";
    d.dir = *flag == '1' ? 'H' : *flag == '2' ? 'R' : 0;
    const char* platform = j["stbStop"]["dPlatfS"] | (j["stbStop"]["dPltfS"]["txt"] | "");
    copyStr(d.platform, platform, sizeof d.platform);
    d.track = trackAt(at(common.places, j["stbStop"]["locX"] | -1, NOWHERE), platform);
    if (!isWanted(d, want)) return;  // compare the stored value so web chips and filter agree
    n++;
    d.kind = prod.kind;
    d.op = at<uint8_t>(common.operators, prod.op, 0);
    d.stop = 0;
    copyStr(d.dest, j["dirTxt"] | "", sizeof d.dest);
    d.dest[std::unique(d.dest, d.dest + strlen(d.dest), [](char a, char b) { return a == ' ' && b == ' '; }) - d.dest] = 0;  // "S  Rissen"
    d.plan = hafasSecs(date, ts);
    const char* tr = j["stbStop"]["dTimeR"] | "";
    d.real = (strlen(tr) == 6 || strlen(tr) == 8) ? hafasSecs(date, tr) : -1;
    d.cancelled = (j["isCncl"] | false) || (j["stbStop"]["dCncl"] | false);
  });
  return ok ? n : -1;
}

Secs effective(const Departure& d) { return d.real >= 0 ? d.real : d.plan; }

int delayMin(const Departure& d) {
  return d.real > d.plan ? int((d.real - d.plan) / 60) : 0;
}

void sortDepartures(Departure* d, int n) {
  std::stable_sort(d, d + n, [](const Departure& a, const Departure& b) { return effective(a) < effective(b); });
}

int addLine(LineInfo* out, int n, int max, const char* line, char dir, const char* dest, Kind kind, uint8_t op) {
  if (!*line) return n;
  int k = 0;
  while (k < n && !sameLine(out[k].name, line, strlen(line))) k++;
  if (k == n) {
    if (n >= max) return n;
    out[n] = LineInfo{};
    copyStr(out[n++].name, line, LINE_LEN);
  }
  if (out[k].kind == Kind::OTHER) out[k].kind = kind;
  if (!out[k].op) out[k].op = op;
  if (!dir || !*dest) return n;
  char* to = out[k].to[dir == 'R'];
  size_t used = strlen(to);
  if (!used) copyStr(to, dest, sizeof out[k].to[0]);
  else if (!strstr(to, dest) && used + 3 + strlen(dest) < sizeof out[k].to[0]) strcat(strcat(to, " / "), dest);
  return n;
}

void sortLines(LineInfo* out, int n) {
  std::sort(out, out + n, [](const LineInfo& a, const LineInfo& b) {
    long na = strtol(a.name, nullptr, 10), nb = strtol(b.name, nullptr, 10);
    return na != nb ? na < nb : strcmp(a.name, b.name) < 0;
  });
}

int uniqueLines(const Departure* d, int n, LineInfo* out, int max) {
  int u = 0;
  for (int i = 0; i < n; i++) u = addLine(out, u, max, d[i].line, d[i].dir, d[i].dest, d[i].kind, d[i].op);
  sortLines(out, u);
  return u;
}

int uniqueTracks(const Departure* d, int n, TrackInfo* out, int max) {
  int count = 0;
  for (int i = 0; i < n; i++) {
    int k = 0;
    while (k < count && out[k].id != d[i].track) k++;
    if (k == count) {
      if (count >= max) continue;
      out[count++] = TrackInfo{d[i].track, 0, {}};
    }
    TrackInfo& t = out[k];
    bool known = t.n >= sizeof t.trips;
    for (int j = 0; j < t.n && !known; j++) known = !strcmp(d[t.trips[j]].line, d[i].line) && !strcmp(d[t.trips[j]].dest, d[i].dest);
    if (!known) t.trips[t.n++] = i;
  }
  std::stable_sort(out, out + count, [d](const TrackInfo& a, const TrackInfo& b) {
    const char *pa = d[a.trips[0]].platform, *pb = d[b.trips[0]].platform;
    const long na = strtol(pa, nullptr, 10), nb = strtol(pb, nullptr, 10);
    return na != nb ? na < nb : strcmp(pa, pb) < 0;
  });
  return count;
}

static bool wordByte(unsigned char c) { return isalnum(c) || c >= 0x80; }  // UTF-8 letters like ü count as word

// "Söllingen (b. Karlsruhe)" without the city: what is left between the brackets means nothing. p = where the city was
static char* dropBrackets(char* s, char* p) {
  char *from = p, *to = p + strcspn(p, "()");
  while (from > s && from[-1] != '(' && from[-1] != ')') from--;
  if (from == s || from[-1] != '(' || *to != ')') return p;
  char rest[4] = "";
  size_t n = 0;
  for (const char* q = from; q < to; q++) {
    if (!wordByte(*q)) continue;
    if (n + 1 >= sizeof rest) return p;
    rest[n++] = *q;
  }
  if (n && strcmp(rest, "b") && strcmp(rest, "bei") && strcmp(rest, "in")) return p;
  memmove(from - 1, to + 1, strlen(to + 1) + 1);
  return from - 1;
}

void hideWords(char* s, const char* csv) {
  if (!s || !csv || !*csv) return;
  char out[64], tmp[64];
  copyStr(out, s, sizeof out);
  copyStr(tmp, csv, sizeof tmp);
  for (char* w = strtok(tmp, ","); w; w = strtok(nullptr, ",")) {
    while (*w == ' ') w++;
    size_t n = strlen(w);
    while (n && w[n - 1] == ' ') w[--n] = 0;
    if (!n) continue;
    for (char* p = out; *p;) {
      bool hit = !strncasecmp(p, w, n) && (p == out || !wordByte(p[-1])) && !wordByte(p[n]);
      if (hit) memmove(p, p + n, strlen(p + n) + 1), p = dropBrackets(out, p);
      else p++;
    }
  }
  // tidy up: no leading/trailing separators, single spaces
  char clean[64];
  size_t k = 0;
  for (const char* p = out; *p; p++) {
    if (*p == ' ' && (k == 0 || clean[k - 1] == ' ' || clean[k - 1] == '(')) continue;
    if (*p == ')' && k && clean[k - 1] == ' ') k--;
    if ((*p == ',' || *p == '-') && k == 0) continue;
    clean[k++] = *p;
  }
  while (k && (clean[k - 1] == ' ' || clean[k - 1] == ',' || clean[k - 1] == '-')) k--;
  clean[k] = 0;
  if (k) copyStr(s, clean, strlen(s) + 1);
}
