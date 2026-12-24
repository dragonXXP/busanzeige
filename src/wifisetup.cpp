#include "wifisetup.h"
#include <Preferences.h>
#include <WiFi.h>
#include "display.h"
#include "keyboard_layout.h"
#include "touch.h"

constexpr int WS_MAX_NETS = 20, WS_PER_PAGE = 5, WS_LIST_Y = 40, WS_LIST_H = 32, WS_NAV_Y = 204, WS_NAV_H = 32;
constexpr uint32_t CONNECT_MS = 15000, RETRY_MS = 30000;

struct Net {
  char ssid[33];
  int rssi;
  bool open;
};
static Net nets[WS_MAX_NETS];
static int netCount = 0, listPage = 0;
static enum { LIST, PASSWORD } screen = LIST;
static int chosen = -1;
static char pass[64];
static KbPage kbPage = KbPage::LOWER;
static uint32_t lastRetry = 0;
static char savedSsid[33];
static bool manualMode = false;
constexpr int BACK_X = 110, BACK_W = 100;

static Preferences prefs;

bool wifiHasSaved() {
  prefs.begin("wifi", true);
  bool has = prefs.isKey("ssid");
  if (has) prefs.getString("ssid", savedSsid, sizeof savedSsid);
  prefs.end();
  return has;
}

const char* wifiSavedSsid() { return savedSsid; }

void wifiForget() {
  prefs.begin("wifi", false);
  prefs.clear();
  prefs.end();
  WiFi.disconnect(true, true);  // eraseap: WiFi.begin() also persisted them in the SDK's own NVS
}

void wifiConnectSaved() {
  prefs.begin("wifi", true);
  String s = prefs.getString("ssid", ""), p = prefs.getString("pass", "");
  prefs.end();
  if (s.isEmpty()) return;
  WiFi.mode(WIFI_STA);
  WiFi.begin(s.c_str(), p.c_str());
}

static void drawList() {
  tft.fillScreen(ui.bg);
  tft.fillRect(0, 0, 320, 35, ui.head);
  textAt(tft, 10, 26, u8g2_font_helvB18_tf, ui.headText, "WLAN wählen");
  button(236, 4, 78, 27, "Suchen", false);
  if (netCount == 0) textAt(tft, 16, 110, u8g2_font_helvR14_tf, ui.muted, "Keine Netzwerke gefunden");
  for (int i = 0; i < WS_PER_PAGE; i++) {
    int idx = listPage * WS_PER_PAGE + i;
    if (idx >= netCount) break;
    int y = WS_LIST_Y + i * WS_LIST_H;
    tft.fillRect(0, y, 320, WS_LIST_H - 2, i % 2 ? ui.alt : ui.bg);
    textAt(tft, 10, y + 21, u8g2_font_helvR14_tf, ui.text, nets[idx].ssid);
    int bars = nets[idx].rssi > -55 ? 4 : nets[idx].rssi > -65 ? 3 : nets[idx].rssi > -75 ? 2 : 1;
    for (int b = 0; b < 4; b++)
      tft.fillRect(290 + b * 6, y + 22 - (b + 1) * 4, 4, (b + 1) * 4, b < bars ? ui.text : ui.panel);
    if (!nets[idx].open) textAt(tft, 270, y + 21, u8g2_font_helvR10_tf, ui.muted, "*");
  }
  int pages = (netCount + WS_PER_PAGE - 1) / WS_PER_PAGE;
  if (pages > 1) {
    button(8, WS_NAV_Y, 80, WS_NAV_H, "<", false);
    button(232, WS_NAV_Y, 80, WS_NAV_H, ">", false);
  }
  if (manualMode) button(BACK_X, WS_NAV_Y, BACK_W, WS_NAV_H, "Zurück", false);
}

static void scan() {
  drawMessage("WLAN wählen", "Suche Netzwerke ...");
  int n = WiFi.scanNetworks();  // sorted by signal strength
  if (n < 0) {  // scan fails while the STA is still trying to (re)connect
    WiFi.disconnect();
    delay(200);
    n = WiFi.scanNetworks();
  }
  netCount = 0;
  for (int i = 0; i < n && netCount < WS_MAX_NETS; i++) {
    String s = WiFi.SSID(i);
    if (s.isEmpty()) continue;
    bool dup = false;
    for (int k = 0; k < netCount && !dup; k++) dup = s == nets[k].ssid;
    if (dup) continue;
    copyStr(nets[netCount].ssid, s.c_str(), sizeof nets[0].ssid);
    nets[netCount].rssi = WiFi.RSSI(i);
    nets[netCount].open = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
    netCount++;
  }
  WiFi.scanDelete();
  listPage = 0;
  drawList();
}

static void drawPasswordField() {
  tft.fillRect(0, 36, 320, KB_TOP - 36, ui.bg);
  tft.drawRoundRect(6, 42, 308, 32, 6, ui.muted);
  // show the tail that fits
  const char* shown = pass;
  u8f.setFont(u8g2_font_helvR14_tf);
  while (*shown && u8f.getUTF8Width(shown) > 290) shown++;
  textAt(tft, 14, 64, u8g2_font_helvR14_tf, ui.text, *pass ? shown : "");
  if (!*pass) textAt(tft, 14, 64, u8g2_font_helvR14_tf, ui.muted, "Passwort");
}

static void drawKeyboard() {
  for (int r = 0; r < KB_ROWS; r++) {
    int n;
    const Key* k = keyRow(kbPage, r, n);
    for (int c = 0, x = 0; c < n; x += k[c++].w) {
      int y = KB_TOP + r * KB_ROW_H;
      bool special = k[c].code < 0;
      uint16_t bg = k[c].code == KEY_OK ? ui.head : special ? ui.panel : ui.key;
      tft.fillRect(x, y, k[c].w, KB_ROW_H, ui.alt);
      tft.fillRoundRect(x + 2, y + 2, k[c].w - 4, KB_ROW_H - 4, 5, bg);
      u8f.setFont(u8g2_font_helvB12_tf);
      int tw = u8f.getUTF8Width(k[c].label);
      textAt(tft, x + (k[c].w - tw) / 2, y + 26, u8g2_font_helvB12_tf, k[c].code == KEY_OK ? ui.headText : ui.text,
             k[c].label);
    }
  }
}

static void drawPassword() {
  tft.fillScreen(ui.bg);
  tft.fillRect(0, 0, 320, 35, ui.head);
  textAt(tft, 10, 25, u8g2_font_helvB14_tf, ui.headText, nets[chosen].ssid);
  drawPasswordField();
  drawKeyboard();
}

static bool connect(const char* ssid, const char* pw) {
  drawMessage("Verbinde ...", ssid);
  WiFi.disconnect();
  WiFi.begin(ssid, pw);
  for (uint32_t t = millis(); millis() - t < CONNECT_MS;) {
    if (WiFi.status() == WL_CONNECTED) {
      prefs.begin("wifi", false);
      prefs.putString("ssid", ssid);
      prefs.putString("pass", pw);
      prefs.end();
      copyStr(savedSsid, ssid, sizeof savedSsid);
      return true;
    }
    delay(100);
  }
  WiFi.disconnect();
  drawMessage("Fehler", "Verbindung fehlgeschlagen");
  delay(2000);
  return false;
}

void wifiSetupStart(bool manual) {
  manualMode = manual;
  WiFi.mode(WIFI_STA);
  screen = LIST;
  lastRetry = millis();
  scan();
}

int wifiSetupLoop() {
  if (!manualMode && screen == LIST && WiFi.status() == WL_CONNECTED) return SETUP_CONNECTED;  // background retry worked
  if (!manualMode && screen == LIST && millis() - lastRetry > RETRY_MS) {
    lastRetry = millis();  // also when nothing is saved: don't hit NVS every loop
    if (wifiHasSaved()) wifiConnectSaved();
  }
  int x, y;
  if (!touchGet(x, y)) return SETUP_NONE;

  if (screen == LIST) {
    int pages = (netCount + WS_PER_PAGE - 1) / WS_PER_PAGE;
    if (y < 36 && x > 230) {
      scan();
    } else if (manualMode && y >= WS_NAV_Y && x >= BACK_X && x < BACK_X + BACK_W) {
      return SETUP_BACK;
    } else if (y >= WS_NAV_Y && pages > 1) {
      if (x < 100 && listPage > 0) listPage--, drawList();
      if (x > 220 && listPage < pages - 1) listPage++, drawList();
    } else if (y >= WS_LIST_Y && y < WS_LIST_Y + WS_PER_PAGE * WS_LIST_H) {
      int idx = listPage * WS_PER_PAGE + (y - WS_LIST_Y) / WS_LIST_H;
      if (idx < netCount) {
        chosen = idx;
        if (nets[idx].open) {
          if (connect(nets[idx].ssid, "")) return SETUP_CONNECTED;
          drawList();
        } else {
          pass[0] = 0;
          kbPage = KbPage::LOWER;
          screen = PASSWORD;
          drawPassword();
        }
      }
    }
    return SETUP_NONE;
  }

  int k = keyAt(kbPage, x, y);
  size_t len = strlen(pass);
  switch (k) {
    case KEY_NONE: return SETUP_NONE;
    case KEY_SHIFT:
      kbPage = kbPage == KbPage::LOWER     ? KbPage::UPPER
               : kbPage == KbPage::UPPER   ? KbPage::LOWER
               : kbPage == KbPage::SYMBOLS ? KbPage::SYMBOLS2
                                           : KbPage::SYMBOLS;
      drawKeyboard();
      return SETUP_NONE;
    case KEY_PAGE:
      kbPage = (kbPage == KbPage::LOWER || kbPage == KbPage::UPPER) ? KbPage::SYMBOLS : KbPage::LOWER;
      drawKeyboard();
      return SETUP_NONE;
    case KEY_BACKSPACE:
      if (len) pass[len - 1] = 0;
      break;
    case KEY_CANCEL:
      screen = LIST;
      lastRetry = millis();
      drawList();
      return SETUP_NONE;
    case KEY_OK:
      if (connect(nets[chosen].ssid, pass)) return SETUP_CONNECTED;
      screen = LIST;
      lastRetry = millis();
      drawList();
      return SETUP_NONE;
    default:
      if (len < sizeof pass - 1) pass[len] = char(k), pass[len + 1] = 0;
  }
  drawPasswordField();
  return SETUP_NONE;
}
