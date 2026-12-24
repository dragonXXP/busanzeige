#include "provider.h"
#include "efa_client.h"
#include "hafas.h"

int providerBoard(const Provider& p, const char* lid, const Wanted& want, int limit, int& seen, Departure* out, int max, Secs from) {
  switch (p.protocol) {
    case Protocol::HAFAS: return hafasStationBoard(p, lid, want, limit, seen, out, max, from);
    case Protocol::EFA: return efaBoard(p.endpoint, lid, want, limit, seen, out, max, from);
  }
  return -1;
}

int providerLines(const Provider& p, const char* lid, Departure* deps, int ahead, int& found, LineInfo* out, int max) {
  // look far ahead, so rarer lines can be ticked too
  int seen;
  found = providerBoard(p, lid, Wanted(), ahead, seen, deps, ahead);
  if (found < 0) return -1;
  const int n = uniqueLines(deps, found, out, max);
  // EFA also knows the stop's complete line list, but that misses some trains: combine both
  return p.protocol == Protocol::EFA ? efaLines(p.endpoint, lid, out, n, max) : n;
}

int providerSearch(const Provider& p, const char* query, JsonDocument& result) {
  switch (p.protocol) {
    case Protocol::HAFAS: return hafasSearch(p, query, result);
    case Protocol::EFA: return efaSearch(p.endpoint, query, result);
  }
  return -1;
}
