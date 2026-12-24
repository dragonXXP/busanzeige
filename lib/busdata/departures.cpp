#include "departures.h"
#include <algorithm>
#include <cstdlib>
#include <cctype>
#include <cstring>
#include <strings.h>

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

void stationBoardFilter(JsonDocument& f) {
  f.clear();
  JsonObject r = f["svcResL"].add<JsonObject>();
  r["err"] = true;
  JsonObject res = r["res"].to<JsonObject>();
  res["common"]["prodL"].add<JsonObject>()["name"] = true;
  JsonObject j = res["jnyL"].add<JsonObject>();
  j["prodX"] = true;
  j["dirTxt"] = true;
  j["dirFlg"] = true;
  j["date"] = true;
  j["isCncl"] = true;
  j["stbStop"]["dTimeS"] = true;
  j["stbStop"]["dTimeR"] = true;
  j["stbStop"]["dCncl"] = true;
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

int parseStationBoard(JsonDocument& doc, const char* csv, Departure* out, int max, Secs from) {
  JsonObject r = doc["svcResL"][0];
  const char* err = r["err"] | "";
  if (strcmp(err, "OK")) return -1;
  JsonArray prods = r["res"]["common"]["prodL"];
  int n = 0;
  for (JsonObject j : r["res"]["jnyL"].as<JsonArray>()) {
    if (!makeRoom(out, n, max, from)) break;
    const char* date = j["date"] | "";
    const char* ts = j["stbStop"]["dTimeS"] | "";
    if (strlen(date) != 8 || (strlen(ts) != 6 && strlen(ts) != 8)) continue;
    const char* name = prods[j["prodX"] | -1]["name"] | "?";
    if (!strncmp(name, "Bus", 3)) {
      name += 3;
      while (*name == ' ') name++;
    }
    Departure& d = out[n];
    copyStr(d.line, name, sizeof d.line);
    const char* flag = j["dirFlg"] | "";
    d.dir = *flag == '1' ? 'H' : *flag == '2' ? 'R' : 0;
    if (!lineAllowed(d.line, d.dir, csv)) continue;  // compare the stored value so web chips and filter agree
    n++;
    d.stop = 0;
    copyStr(d.dest, j["dirTxt"] | "", sizeof d.dest);
    d.plan = hafasSecs(date, ts);
    const char* tr = j["stbStop"]["dTimeR"] | "";
    d.real = (strlen(tr) == 6 || strlen(tr) == 8) ? hafasSecs(date, tr) : -1;
    d.cancelled = (j["isCncl"] | false) || (j["stbStop"]["dCncl"] | false);
  }
  return n;
}

Secs effective(const Departure& d) { return d.real >= 0 ? d.real : d.plan; }

int delayMin(const Departure& d) {
  return d.real > d.plan ? int((d.real - d.plan) / 60) : 0;
}

void sortDepartures(Departure* d, int n) {
  std::stable_sort(d, d + n, [](const Departure& a, const Departure& b) { return effective(a) < effective(b); });
}

int addLine(LineInfo* out, int n, int max, const char* line, char dir, const char* dest) {
  if (!*line) return n;
  int k = 0;
  while (k < n && !sameLine(out[k].name, line, strlen(line))) k++;
  if (k == n) {
    if (n >= max) return n;
    out[n] = LineInfo{};
    copyStr(out[n++].name, line, LINE_LEN);
  }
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
  for (int i = 0; i < n; i++) u = addLine(out, u, max, d[i].line, d[i].dir, d[i].dest);
  sortLines(out, u);
  return u;
}

static bool wordByte(unsigned char c) { return isalnum(c) || c >= 0x80; }  // UTF-8 letters like ü count as word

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
      if (hit) memmove(p, p + n, strlen(p + n) + 1);
      else p++;
    }
  }
  // tidy up: no leading/trailing separators, single spaces
  char clean[64];
  size_t k = 0;
  for (const char* p = out; *p; p++) {
    if (*p == ' ' && (k == 0 || clean[k - 1] == ' ')) continue;
    if ((*p == ',' || *p == '-') && k == 0) continue;
    clean[k++] = *p;
  }
  while (k && (clean[k - 1] == ' ' || clean[k - 1] == ',' || clean[k - 1] == '-')) k--;
  clean[k] = 0;
  if (k) copyStr(s, clean, strlen(s) + 1);
}
