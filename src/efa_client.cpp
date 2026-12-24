#include "efa_client.h"
#include "efa.h"
#include "net.h"

int efaBoard(const char* base, const char* stopId, const Wanted& want, int limit, int& seen, Departure* out, int max, Secs from) {
  String url = String(base) +
               "XML_DM_REQUEST?outputFormat=rapidJSON&type_dm=stop&mode=direct&useRealtime=1&limit=" + String(limit) +
               "&name_dm=" + urlEncode(stopId);
  int n = -1;
  return httpRead(url.c_str(), nullptr, [&](JsonIn& in) { return (n = readEfaDepartures(in, want, seen, out, max, from)) >= 0; }) ? n : -1;
}

int efaLines(const char* base, const char* stopId, LineInfo* out, int n, int max) {
  String url = String(base) + "XML_SERVINGLINES_REQUEST?outputFormat=rapidJSON&type_sl=stopID&mode=odv&name_sl=" +
               urlEncode(stopId);
  httpRead(url.c_str(), nullptr, [&](JsonIn& in) { return n = readEfaLines(in, out, n, max), true; });
  return n;  // without an answer the lines from the departures are still useful
}

int efaSearch(const char* base, const char* query, JsonDocument& result) {
  String url = String(base) + "XML_STOPFINDER_REQUEST?outputFormat=rapidJSON&type_sf=any&anyObjFilter_sf=2&name_sf=" +
               urlEncode(query);
  JsonDocument filter, doc;
  efaStopFilter(filter);
  if (!httpJson(url.c_str(), nullptr, filter, doc)) return -1;
  return parseEfaStops(doc, result.to<JsonArray>(), 10);
}
