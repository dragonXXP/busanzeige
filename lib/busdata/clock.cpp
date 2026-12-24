#include "clock.h"

// days-from-civil (Howard Hinnant)
static long daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  const long era = (y >= 0 ? y : y - 399) / 400;
  const long yoe = y - era * 400;
  const long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

static LocalTime civil(Secs s) {
  Secs days = s / 86400, rest = s % 86400;
  if (rest < 0) rest += 86400, days--;
  const Secs z = days + 719468;
  const Secs era = (z >= 0 ? z : z - 146096) / 146097;
  const long doe = long(z - era * 146097);
  const long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const long mp = (5 * doy + 2) / 153;
  LocalTime t;
  t.day = int(doy - (153 * mp + 2) / 5 + 1);
  t.month = int(mp + (mp < 10 ? 3 : -9));
  t.year = int(yoe + era * 400 + (t.month <= 2));
  t.hour = int(rest / 3600), t.minute = int(rest / 60 % 60), t.second = int(rest % 60);
  return t;
}

Secs utcSecs(int y, int m, int d, int hour, int minute, int second) {
  return Secs(daysFromCivil(y, m, d)) * 86400 + hour * 3600L + minute * 60L + second;
}

static Secs lastSunday(int year, int month) {  // 01:00 UTC, when the EU changes its clocks
  const long d = daysFromCivil(year, month, 31);
  return Secs(d - (d + 4) % 7) * 86400 + 3600;  // 1970-01-01 was a Thursday
}

int berlinOffset(Secs utc) {
  const int y = civil(utc).year;
  return utc >= lastSunday(y, 3) && utc < lastSunday(y, 10) ? 7200 : 3600;
}

Secs berlinToUtc(int y, int m, int d, int hour, int minute, int second) {
  const Secs local = utcSecs(y, m, d, hour, minute, second);
  return local - berlinOffset(local - 3600);  // in the doubled autumn hour this picks the second pass
}

LocalTime berlinLocal(Secs utc) { return civil(utc + berlinOffset(utc)); }
