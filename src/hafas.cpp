#include "hafas.h"
#include "net.h"

// HAFAS mgate (same requests as hafas-client). Client and key per provider, see providers.cpp.
static void header(JsonDocument& req, const Provider& p) {
  deserializeJson(req, p.hafasAuth ? p.hafasAuth : "{}");
  req["lang"] = "de";
}

static bool post(const char* endpoint, JsonDocument& req, JsonDocument& filter, JsonDocument& doc) {
  String body;
  serializeJson(req, body);
  return httpJson(endpoint, body.c_str(), filter, doc);
}

int hafasStationBoard(const Provider& p, const char* lid, const Wanted& want, int limit, int& seen, Departure* out, int max, Secs from) {
  JsonDocument req, filter, doc;
  header(req, p);
  JsonObject r = req["svcReqL"].add<JsonObject>();
  r["meth"] = "StationBoard";
  r["req"]["type"] = "DEP";
  r["req"]["stbLoc"]["lid"] = lid;
  r["req"]["maxJny"] = limit;  // lines and platforms are filtered here, not by the server
  r["req"]["dur"] = 1440;      // a whole day: on a quiet evening the next bus leaves tomorrow
  stationBoardFilter(filter);
  if (!post(p.endpoint, req, filter, doc)) return -1;
  seen = doc["svcResL"][0]["res"]["jnyL"].size();
  return parseStationBoard(doc, want, out, max, from);
}

int hafasSearch(const Provider& p, const char* query, JsonDocument& result) {
  JsonDocument req, filter, doc;
  header(req, p);
  JsonObject r = req["svcReqL"].add<JsonObject>();
  r["meth"] = "LocMatch";
  JsonObject in = r["req"]["input"].to<JsonObject>();
  in["field"] = "S";
  in["loc"]["type"] = "S";
  in["loc"]["name"] = query;
  in["maxLoc"] = 10;
  JsonObject f = filter["svcResL"].add<JsonObject>();
  f["err"] = true;
  JsonObject loc = f["res"]["match"]["locL"].add<JsonObject>();
  loc["name"] = true;
  loc["lid"] = true;
  if (!post(p.endpoint, req, filter, doc)) return -1;
  JsonObject s = doc["svcResL"][0];
  if (strcmp(s["err"] | "", "OK")) return -1;
  JsonArray outArr = result.to<JsonArray>();
  for (JsonObject l : s["res"]["match"]["locL"].as<JsonArray>()) {
    JsonObject o = outArr.add<JsonObject>();
    o["name"] = l["name"];
    o["lid"] = l["lid"];
  }
  return outArr.size();
}
