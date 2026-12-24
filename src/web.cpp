#include "web.h"
#include <ESPmDNS.h>
#include <WebServer.h>
#include <time.h>
#include "auth.h"
#include "board.h"
#include "display.h"
#include "fetcher.h"
#include "ota.h"
#include "provider.h"
#include "session.h"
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

static void sendJson(int code, JsonDocument& doc) {
  String out;
  serializeJson(doc, out);
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", out);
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
  static char buf[SETTINGS_JSON_LEN];
  settingsToJson(*live, buf, sizeof buf);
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

// everything the page needs at the start
static void handleState() {
  JsonDocument out;
  out["version"] = FW_VERSION;
  out["host"] = HOSTNAME;
  out["password"] = authEnabled();
  JsonArray nets = out["providers"].to<JsonArray>();
  for (int i = 0; i < providerCount(); i++) {
    JsonObject o = nets.add<JsonObject>();
    o["id"] = providerAt(i).id;
    o["name"] = providerAt(i).name;
  }
  JsonArray designs = out["designs"].to<JsonArray>();
  for (int i = 0; i < themeCount(); i++) {
    const Theme& t = themeAt(i);
    JsonObject o = designs.add<JsonObject>();
    o["id"] = t.id;
    o["name"] = t.name;
    o["head"] = hex(t.light.head);
    o["text"] = hex(t.light.headText);
    o["stripe"] = hex(t.light.stripe);
    o["row"] = hex(t.light.row1);
  }
  sendJson(200, out);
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
  static LineInfo lines[MAX];
  String lid = server.arg("lid");
  if (lid.isEmpty()) return server.send(400, "application/json", "[]");
  const Provider& p = requestProvider();
  int n = providerLines(p, lid.c_str(), scratch, SCRATCH, lines, MAX);
  if (n < 0) return server.send(502, "application/json", "[]");
  JsonDocument out;
  JsonArray a = out.to<JsonArray>();
  for (int i = 0; i < n; i++) {
    JsonObject o = a.add<JsonObject>();
    o["name"] = lines[i].name;
    o["H"] = lines[i].to[0];
    o["R"] = lines[i].to[1];
    o["color"] = hex(officialColor(p.id, lines[i].name));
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
static void sendBand(TFT_eSprite& g, int) {
  for (int y = 0; y < BAND_H; y++)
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
  JsonArray rows = out["rows"].to<JsonArray>();
  for (int i = 0; i < b.n; i++) {
    JsonObject o = rows.add<JsonObject>();
    o["line"] = b.rows[i].line, o["stop"] = b.rows[i].stop, o["dest"] = b.rows[i].dest, o["mins"] = b.rows[i].mins;
    o["color"] = hex(lineColor(s, b.rows[i].line));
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
  route("/api/settings", HTTP_GET, handleGetSettings);
  route("/api/settings", HTTP_POST, handlePostSettings);
  route("/api/preview", HTTP_POST, handlePreview);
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
