#include "web.h"
#include <ESPmDNS.h>
#include <WebServer.h>
#include <time.h>
#include <algorithm>
#include <memory>
#include "auth.h"
#include "board.h"
#include "design_pictures.h"
#include "display.h"
#include "fetcher.h"
#include "net.h"
#include "ota.h"
#include "provider.h"
#include "session.h"
#include "pace.h"
#include "stage.h"
#include "store.h"
#include "themes.h"
#include "web_page.h"
#include "wifisetup.h"

const char HOSTNAME[] = "busanzeige";
static WebServer server(80);
static Settings* live;
static void (*onSaved)();
static LoginGuard guard;
static Settings draft;  // work space of the handlers below; static: keep off the 8 KB loop stack

// Sends in small pieces: a second copy of a long answer would not fit into the memory.
struct Pieces {
  char buf[512];
  size_t n = 0;
  bool gone = false;  // a phone that left the WLAN blocks every write for 10 s: skip the rest
  size_t write(uint8_t c) { return write(&c, 1); }
  size_t write(const uint8_t* p, size_t len) {
    for (size_t i = 0; i < len; i++) {
      if (n == sizeof buf) flush();
      buf[n++] = p[i];
    }
    return len;
  }
  void text(const char* s) { write(reinterpret_cast<const uint8_t*>(s), strlen(s)); }
  void flush() {
    const uint32_t t = millis();
    if (n && !gone) server.sendContent(buf, n), gone = millis() - t > 2000;
    n = 0;
  }
};
static void sendJson(int code, JsonDocument& doc) {
  if (doc.overflowed()) return server.send(503, "application/json", "{\"ok\":false,\"error\":\"Zu wenig Speicher\"}");
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(measureJson(doc));
  server.send(code, "application/json", "");
  Pieces out;
  serializeJson(doc, out);
  out.flush();
}
static void sendResult(int code, const char* error = nullptr) {
  JsonDocument out;
  out["ok"] = !error;
  if (error) out["error"] = error;
  sendJson(code, out);
}
static void sendPage(const char* html) {
  server.sendHeader("Cache-Control", "no-store");
  server.sendHeader("X-Frame-Options", "SAMEORIGIN");
  server.send_P(200, "text/html; charset=utf-8", html);
}

// --- access ---
static bool loggedIn() {
  if (!authEnabled()) return true;
  char sid[TOKEN_LEN + 1];
  return cookieValue(server.header("Cookie").c_str(), "sid", sid, sizeof sid) && authTokenOk(sid);
}

// true = go on; otherwise the answer has been sent
static bool admit(bool needsLogin) {
  if (!hostAllowed(server.header("Host").c_str())) return sendResult(403, "Bitte die IP-Adresse der Anzeige verwenden."), false;
  // JSON content type forces a CORS preflight, so other websites can't send anything here
  if (server.method() == HTTP_POST && !server.header("Content-Type").startsWith("application/json")) return sendResult(415, "JSON erwartet"), false;
  if (needsLogin && !loggedIn()) return sendResult(401, "Bitte anmelden."), false;
  return true;
}

static void route(const char* path, HTTPMethod method, void (*handler)(), bool needsLogin = true) {
  server.on(path, method, [=] {
    if (admit(needsLogin)) handler();
  });
}
static void page(const char* path, const char* html) {
  server.on(path, HTTP_GET, [=] {
    if (admit(false)) sendPage(loggedIn() ? html : LOGIN_PAGE);
  });
}

static bool readBody(JsonDocument& doc) { return !deserializeJson(doc, server.arg("plain").c_str()); }

static void sendCookie(const char* value, long seconds) {
  char c[128];
  snprintf(c, sizeof c, "sid=%s; Path=/; Max-Age=%ld; HttpOnly; SameSite=Strict", value, seconds);
  server.sendHeader("Set-Cookie", c);
}

static bool checkPassword(const char* password) {  // sends the answer if it is wrong
  const uint32_t wait = guard.waitMs(millis());
  if (wait) {
    char t[64];
    snprintf(t, sizeof t, "Zu viele Versuche. Bitte %u s warten.", unsigned(wait / 1000 + 1));
    return sendResult(429, t), false;
  }
  if (authPasswordOk(password)) return guard.succeeded(), true;
  guard.failed(millis());
  return sendResult(403, "Falsches Passwort."), false;
}

static void handleLogin() {
  JsonDocument in;
  if (!readBody(in)) return sendResult(400, "Ungültige Anfrage");
  if (authEnabled() && !checkPassword(in["password"] | "")) return;
  sendCookie(authToken(), 180L * 86400);
  sendResult(200);
}

static void handleLogout() {
  sendCookie("", 0);
  sendResult(200);
}

static void handlePassword() {
  JsonDocument in;
  if (!readBody(in)) return sendResult(400, "Ungültige Anfrage");
  const char* next = in["password"] | "";
  const int n = strlen(next);
  if (n && (n < MIN_PASSWORD || n > MAX_PASSWORD)) return sendResult(400, "Das Passwort braucht 4 bis 64 Zeichen.");
  if (authEnabled() && !checkPassword(in["old"] | "")) return;
  if (!authSetPassword(next)) return sendResult(500, "Speichern fehlgeschlagen");
  sendCookie(authToken(), n ? 180L * 86400 : 0);
  sendResult(200);
}

// --- settings ---
static void handleGetSettings() {
  static_assert(SETTINGS_JSON_LEN <= WORK_BYTES, "");
  char* const buf = static_cast<char*>(workMemory());
  settingsToJson(*live, buf, SETTINGS_JSON_LEN);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", buf);
}

static void handlePostSettings() {
  Settings& s = draft;
  s = *live;          // keeps the look if an old page doesn't send it
  if (!settingsFromJson(server.arg("plain").c_str(), s)) return sendResult(400, "Ungültige Einstellungen");
  if (!saveSettings(s)) return sendResult(500, "Speichern fehlgeschlagen");
  *live = s;
  onSaved();
  sendResult(200);
}

static String hex(uint32_t c) {
  char h[8];
  snprintf(h, sizeof h, "#%06x", unsigned(c & 0xFFFFFF));
  return h;
}

// One entry at a time: all designs and vehicles in one document leave hardly any memory
// while departures are being loaded.
template <typename Fill>
static void sendList(Pieces& out, const char* name, int count, Fill fill) {
  out.text(",\""), out.text(name), out.text("\":[");
  for (int i = 0; i < count; i++) {
    JsonDocument o;
    fill(o, i);
    if (i) out.write(',');
    serializeJson(o, out);
  }
  out.write(']');
}

// All designs in one picture, for choosing. The page asks for it with the version, so once is enough.
static void handleDesigns() {
  constexpr size_t PIECE = 1400;
  server.sendHeader("Cache-Control", "private, max-age=31536000, immutable");
  server.setContentLength(sizeof DESIGNS_PNG);
  server.send(200, "image/png", "");
  for (size_t at = 0; at < sizeof DESIGNS_PNG; at += PIECE) {
    const uint32_t t = millis();
    server.sendContent(reinterpret_cast<const char*>(DESIGNS_PNG) + at, std::min(PIECE, sizeof DESIGNS_PNG - at));
    if (millis() - t > 2000) return;  // the phone has left
  }
}

// everything the page needs at the start
static void handleState() {
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  Pieces out;
  out.text("{\"host\":\""), out.text(HOSTNAME), out.write('"');
  sendList(out, "providers", providerCount(), [](JsonDocument& o, int i) {
    o["id"] = providerAt(i).id;
    o["name"] = providerAt(i).name;
  });
  sendList(out, "designs", themeCount(), [](JsonDocument& o, int i) {
    const Theme& t = themeAt(i);
    o["id"] = t.id;
    o["net"] = t.net;
    o["type"] = t.type;
    o["where"] = t.where;
    o["accent"] = hex(accentOf(t));
    o["on"] = hex(textOn(accentOf(t)));
    o["heads"] = t.heads[0] != nullptr;
    o["plain"] = bool(t.traits & (PLAIN | INVERSE));
    int pic = 0;  // its place in the picture, see handleDesigns()
    while (pic < DESIGN_PICTURES && strcmp(DESIGN_PICTURE_OF[pic], t.id)) pic++;
    if (pic < DESIGN_PICTURES) o["pic"] = pic;
  });
  sendList(out, "cars", carCount(), [](JsonDocument& o, int i) {
    o["id"] = carAt(i).id;
    o["name"] = carAt(i).name;
  });
  JsonDocument rest;
  rest["version"] = FW_VERSION;
  rest["pics"] = DESIGN_PICTURES;
  rest["password"] = authEnabled();
  // to check from afar how smoothly it runs
  static const char* const MOVES[PACE_KINDS] = {"car", "rows", "sleigh", "newYear", "snow"};
  for (int i = 0; i < PACE_KINDS; i++) {
    const FrameStats& f = paceStats[i];
    if (!f.frames) continue;
    JsonObject o = rest["frames"][MOVES[i]].to<JsonObject>();
    o["n"] = f.frames, o["ms"] = f.ms, o["max"] = f.most, o["gap"] = f.gap, o["px"] = f.pixels;
  }
  JsonArray waits = rest["pauses"].to<JsonArray>();
  for (const Pause& p : pauses) {
    if (!p.what) continue;
    JsonObject o = waits.add<JsonObject>();
    o["ago"] = (millis() - p.at) / 1000, o["ms"] = p.ms, o["what"] = p.what, o["loading"] = p.loading;
  }
  rest["testing"] = paceTesting();
  rest["heap"] = freeHeap(), rest["heapMin"] = leastHeap(), rest["heapBlock"] = largestBlock();
  for (JsonPair p : rest.as<JsonObject>()) {
    out.text(",\""), out.text(p.key().c_str()), out.text("\":");
    serializeJson(p.value(), out);
  }
  out.write('}');
  out.flush();
  server.sendContent("");
}

static void handleProviders() {
  JsonDocument out;
  JsonArray a = out.to<JsonArray>();
  for (int i = 0; i < providerCount(); i++) {
    JsonObject o = a.add<JsonObject>();
    o["id"] = providerAt(i).id;
    o["name"] = providerAt(i).name;
  }
  sendJson(200, out);
}

// provider param lets the page search right after switching, before saving
static const Provider& requestProvider() {
  return providerById(server.hasArg("provider") ? server.arg("provider").c_str() : live->provider);
}

static void handleSearch() {
  JsonDocument out;
  String q = server.arg("q");
  if (q.length() < 2) {
    out.to<JsonArray>();
    return sendJson(200, out);
  }
  if (providerSearch(requestProvider(), q.c_str(), out) < 0) return server.send(502, "application/json", "[]");
  sendJson(200, out);
}

static void handleLines() {
  constexpr int MAX = 100;  // Essen Hauptbahnhof has about 50
  static_assert(MAX * sizeof(LineInfo) <= WORK_BYTES, "");
  LineInfo* const lines = static_cast<LineInfo*>(workMemory());
  String lid = server.arg("lid");
  if (lid.isEmpty()) return server.send(400, "application/json", "[]");
  const Provider& p = requestProvider();
  int found;
  const int n = providerLines(p, lid.c_str(), scratch, SCRATCH, found, lines, MAX);
  if (n < 0) return server.send(502, "application/json", "{}");
  auto quiet = netPause();  // a long list needs the memory of the connection
  Settings& s = draft;  // only network and vehicles matter here
  s = Settings{};
  copyStr(s.provider, p.id, sizeof s.provider);
  JsonDocument out;
  JsonArray a = out["lines"].to<JsonArray>();
  for (int i = 0; i < n; i++) {
    JsonObject o = a.add<JsonObject>();
    o["name"] = lines[i].name;
    o["H"] = lines[i].to[0];
    o["R"] = lines[i].to[1];
    o["color"] = hex(officialColor(p.id, lines[i].name));
    o["kind"] = int(lines[i].kind);
    o["op"] = lines[i].op;
    o["car"] = carAt(carFor(s, lines[i].name, lines[i].kind, lines[i].op)).id;
  }
  constexpr int MAX_PLATFORMS = 24;
  std::unique_ptr<TrackInfo[]> tracks(new TrackInfo[MAX_PLATFORMS]);
  const int platforms = uniqueTracks(scratch, found, tracks.get(), MAX_PLATFORMS);
  JsonArray list = out["tracks"].to<JsonArray>();
  for (int i = 0; i < platforms; i++) {
    const TrackInfo& t = tracks[i];
    JsonObject o = list.add<JsonObject>();
    char id[9];
    snprintf(id, sizeof id, "%08x", unsigned(t.id));
    o["id"] = static_cast<char*>(id);
    o["name"] = scratch[t.trips[0]].platform;
    JsonArray trips = o["trips"].to<JsonArray>();
    for (int k = 0; k < t.n; k++) {
      const Departure& d = scratch[t.trips[k]];
      JsonArray trip = trips.add<JsonArray>();
      trip.add(d.line);
      trip.add(d.dest);
      trip.add(int(d.kind));
      trip.add(d.op);
    }
  }
  sendJson(200, out);
}

// --- preview: the real painter, sent as run-length coded RGB565 (count - 1, low byte, high byte) ---
static uint8_t packet[1200];
static size_t packed;
static bool gone;  // a phone that left the WLAN blocks every write for 10 s: skip the rest of the picture
static void flushPacket() {
  const uint32_t t = millis();
  if (packed && !gone) server.sendContent(reinterpret_cast<const char*>(packet), packed), gone = millis() - t > 2000;
  packed = 0;
}
static void sendBand(TFT_eSprite& g, int, int h) {
  for (int y = 0; y < h; y++)
    for (int x = 0; x < 320;) {
      const uint16_t c = g.readPixel(x, y);
      int run = 1;
      while (x + run < 320 && run < 256 && g.readPixel(x + run, y) == c) run++;
      if (packed + 3 > sizeof packet) flushPacket();
      packet[packed++] = run - 1, packet[packed++] = c & 255, packet[packed++] = c >> 8;
      x += run;
    }
}

static void handlePreview() {
  Settings& s = draft;
  static Board b;
  JsonDocument in;
  s = *live;
  if (!settingsFromJson(server.arg("plain").c_str(), s) || !readBody(in)) return sendResult(400, "Ungültige Einstellungen");
  const Secs now = time(nullptr);
  const LocalTime t = berlinLocal(now);
  memset(&b, 0, sizeof b);
  int n = 0;
  if (in["demo"].is<JsonArray>()) {  // stops that are not saved yet have no departures: the page sends examples
    for (JsonObject o : in["demo"].as<JsonArray>()) {
      if (n >= 24) break;
      Departure& d = scratch[n++] = Departure{};
      copyStr(d.line, o["line"] | "", sizeof d.line);
      copyStr(d.dest, o["dest"] | "", sizeof d.dest);
      d.real = now + (o["in"] | 0);
      d.plan = d.real - (o["late"] | 0) * 60;
      if (!(o["live"] | true)) d.real = -1;
      d.stop = o["stop"] | 0;
      d.kind = Kind(o["kind"] | 0);
      d.op = o["op"] | 0;
      shortenDest(d.dest, d.stop < s.count ? s.stops[d.stop].name : "", s);
    }
    sortDepartures(scratch, n);
  } else {
    n = fetcherBoard(s, now, scratch, SCRATCH, b.status);
  }
  in.clear();
  b.dark = server.hasArg("dark") ? server.arg("dark") == "1" : darkActive(s.look, nightActive(s.look, t.hour * 60 + t.minute));
  const int total = fillRows(b, scratch, n, s, now, 0);
  fillTitle(b, s, t);

  JsonDocument out;
  const Layout l = boardLayout(b, s);
  out["rowY"] = l.rowY, out["rowH"] = l.rowH, out["xDest"] = l.xDest, out["xMin"] = l.xMin, out["total"] = total;
  if (l.dot) {  // from, to, pixels per LED
    out["off"] = hex(l.dotColor);
    JsonArray dots = out["dots"].to<JsonArray>();
    auto area = [&](int from, int to, int size) {
      JsonArray a = dots.add<JsonArray>();
      a.add(from), a.add(to), a.add(size);
    };
    const int head = headerHeight(s.look);
    if (l.dotHead) area(0, head, 2), area(head, l.rowY, 2);
    area(l.rowY, 240, l.dot);
  }
  JsonArray rows = out["rows"].to<JsonArray>();
  for (int i = 0; i < b.n; i++) {
    JsonObject o = rows.add<JsonObject>();
    o["line"] = b.rows[i].line, o["stop"] = b.rows[i].stop, o["dest"] = b.rows[i].dest, o["mins"] = b.rows[i].mins;
    o["color"] = hex(lineColor(s, b.rows[i].line));
    o["car"] = carAt(b.rows[i].car).id, o["key"] = b.rows[i].key;
  }
  JsonObject official = out["official"].to<JsonObject>();  // also of lines that don't run today
  for (int i = 0; i < s.count; i++) {
    char csv[sizeof s.stops[i].lines];
    copyStr(csv, s.stops[i].lines, sizeof csv);
    for (char* l = strtok(csv, ","); l; l = strtok(nullptr, ",")) {
      if (char* dir = strchr(l, '>')) *dir = 0;
      official[l] = hex(officialColor(s.provider, l));
    }
  }
  String head;
  serializeJson(out, head);
  head += "\n";
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/octet-stream", "");
  server.sendContent(head);
  packed = 0, gone = false;
  paintBoard(b, s, sendBand);
  flushPacket();
  server.sendContent("");
}

// Everything the page needs to play the scene itself: a line of JSON, then pictures as runs (length, ink)
static void putRun(int run, int ink) {
  if (packed + 2 > sizeof packet) flushPacket();
  packet[packed++] = run, packet[packed++] = ink;
}
template <class Pixel>
static void sendPicture(int w, int h, Pixel at) {
  int run = 0, ink = -1;
  for (int i = 0; i < w * h; i++) {
    const int k = at(i % w, i / w);
    if (run && (k != ink || run == 255)) putRun(run, ink), run = 0;
    ink = k, run++;
  }
  putRun(run, ink);
}

static void handleCar() {
  const int i = carIndex(server.arg("id").c_str());
  if (i < 0) return sendResult(404, "Unbekanntes Fahrzeug");
  const Car& car = carAt(i);
  const String line = server.arg("line");
  const uint32_t seed = strtoul(server.arg("seed").c_str(), nullptr, 10);
  const bool dark = server.arg("dark") == "1";
  drawCar(car, line.c_str(), 0, false, seed, carImage);
  const CarLayout l = carLayout(constrain(server.arg("rowH").toInt(), 20, 120), carImage.w, server.arg("left").toInt(), server.arg("right").toInt());
  constexpr int STEP = 40;
  JsonDocument out;
  out["w"] = carImage.w, out["h"] = CAR_H, out["scale"] = l.scale, out["top"] = l.top, out["first"] = l.first;
  out["tile"] = TILE_W, out["manW"] = MAN_W, out["manH"] = MAN_H, out["step"] = STEP;
  uint8_t front[CAR_H];
  carFront(carImage, l.first, front);
  copyArray(front, out["front"].to<JsonArray>());
  JsonArray inks = out["inks"].to<JsonArray>();
  for (int k = 0; k < INKS; k++) inks.add(hex(inkColor(car, k, seed, dark)));
  JsonArray frames = out["frames"].to<JsonArray>();
  for (uint32_t t = 0; server.hasArg("play") && t <= SCENE_MS; t += STEP) {
    const Scene sc = sceneAt(t, l, carImage);
    JsonArray f = frames.add<JsonArray>();
    f.add(sc.x), f.add(sc.open + (sc.boarded ? DOOR_STEPS + 1 : 0)), f.add(sc.manX), f.add(sc.manFrame);
  }
  String head;
  serializeJson(out, head);
  head += "\n";
  out.clear();
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/octet-stream", "");
  server.sendContent(head);
  packed = 0, gone = false;
  static uint8_t track[CAR_H][TILE_W];
  drawTrack(car, track);
  sendPicture(TILE_W, CAR_H, [](int x, int y) { return int(track[y][x]); });
  for (int f = 0; f < 3; f++) sendPicture(MAN_W, MAN_H, [f](int x, int y) { return int(manInk(manRow(f, y)[x])); });
  for (int k = 0; k < (server.hasArg("play") ? 2 * (DOOR_STEPS + 1) : 1); k++) {
    drawCar(car, line.c_str(), k % (DOOR_STEPS + 1), k > DOOR_STEPS, seed, carImage);
    sendPicture(carImage.w, CAR_H, [](int x, int y) { return int(carImage.px[y][x]); });
  }
  flushPacket();
  server.sendContent("");
}

static void handlePlay() {
  JsonDocument in;
  if (readBody(in) && in["test"]) paceTest(constrain(in["test"].as<int>(), 10, 300) * 1000);
  else stagePlay();
  sendResult(200);
}

// --- device ---
static void handleUpdateGet() {
  JsonDocument out;
  const OtaStatus& s = otaStatus();
  out["version"] = FW_VERSION;
  out["state"] = otaStateName(s.state);
  out["latest"] = s.latest;
  out["error"] = s.error;
  sendJson(200, out);
}

static void handleUpdatePost() {
  otaRequestCheck();
  sendResult(202);
}

static void handleWifiForget() {
  sendResult(200);
  delay(300);  // let the response go out
  wifiForget();
  ESP.restart();
}

void webBegin(Settings& s, void (*saved)()) {
  live = &s;
  onSaved = saved;
  page("/", WEB_PAGE);
  page("/dev", DEV_PAGE);
  route("/api/login", HTTP_POST, handleLogin, false);
  route("/api/logout", HTTP_POST, handleLogout, false);
  route("/api/password", HTTP_POST, handlePassword);
  route("/api/state", HTTP_GET, handleState);
  route("/api/designs.png", HTTP_GET, handleDesigns);
  route("/api/settings", HTTP_GET, handleGetSettings);
  route("/api/settings", HTTP_POST, handlePostSettings);
  route("/api/preview", HTTP_POST, handlePreview);
  route("/api/car", HTTP_GET, handleCar);
  route("/api/play", HTTP_POST, handlePlay);
  route("/api/providers", HTTP_GET, handleProviders);
  route("/api/search", HTTP_GET, handleSearch);
  route("/api/lines", HTTP_GET, handleLines);
  route("/api/update", HTTP_GET, handleUpdateGet);
  route("/api/update", HTTP_POST, handleUpdatePost);
  route("/api/wifi/forget", HTTP_POST, handleWifiForget);
  server.onNotFound([] { server.send(404, "text/plain", "Nicht gefunden"); });
  static const char* headers[] = {"Content-Type", "Cookie", "Host"};
  server.collectHeaders(headers, 3);
  server.begin();
  if (MDNS.begin(HOSTNAME)) MDNS.addService("http", "tcp", 80);
}

void webLoop() { server.handleClient(); }
