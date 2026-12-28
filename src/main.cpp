#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <cstring>
#include "auth.h"
#include "board.h"
#include "display.h"
#include "fetcher.h"
#include "ota.h"
#include "pace.h"
#include "stage.h"
#include "store.h"
#include "touch.h"
#include "web.h"
#include "wifisetup.h"

constexpr uint32_t INFO_MS = 20000, PAGE_MS = 10000, WAKE_MS = 30000, CONNECT_MS = 15000, RECONNECT_MS = 30000;

enum class State { WIFI_SETUP, BOARD, INFO };
static State state;
static Settings settings;
static uint32_t infoStart = 0, pageStart = 0, wokenAt = 0, offlineSince = 0, lastReconnect = 0;
static int page = 0, total = 0;
static bool repaint = true;
static bool awake = false;  // tapped while the screen was off at night
static uint8_t wakeLevel = 2;  // brightness then; the info screen can change it until the next start

static bool clockReady() { return time(nullptr) > 1735689600; }  // >= 2025
static bool isNight() {
  if (!clockReady()) return false;
  const LocalTime t = berlinLocal(time(nullptr));
  return nightActive(settings.look, t.hour * 60 + t.minute);
}

static int wantedBacklight() {
  if (state == State::WIFI_SETUP || !isNight()) return settings.look.level;
  if (settings.look.nightLevel) return settings.look.nightLevel;
  if (awake && millis() - wokenAt > WAKE_MS) awake = false;
  return awake || state == State::INFO ? wakeLevel : 0;
}

static void updateBacklight() {
  static int shown = -1;
  const int level = wantedBacklight();
  if (level == shown) return;
  setBacklight(level, shown >= 0 && settings.look.smooth);
  shown = level;
  fetcherScreen(level == 0);
}

static void showUrl(const char* title) {
  char url[48];
  snprintf(url, sizeof url, "http://%s/", WiFi.localIP().toString().c_str());
  drawSetupHint(title, url);
}

// Called twice a second, but paints only when something changed.
static void showBoard() {
  static Board now;
  static bool dark = false;
  if (stageBusy() && !repaint) return;
  if (repaint || dark != darkActive(settings.look, isNight())) repaint = true, displayTheme(settings, dark = darkActive(settings.look, isNight()));
  bool anyLines = false;
  for (int i = 0; i < settings.count; i++) anyLines |= stopActive(settings.stops[i]);
  enum Message { NONE, CLOCK, NO_LINE, NO_STOP };
  static Message message = NONE;
  const Message want = !anyLines ? (settings.count ? NO_LINE : NO_STOP) : clockReady() ? NONE : CLOCK;
  if (want != message) message = want, repaint = true;
  if (want) {
    if (repaint) {
      stageStop();
      if (want == CLOCK) drawMessage("Abfahrten", "Uhrzeit wird geladen ...");
      else showUrl(want == NO_LINE ? "Keine Linie ausgewählt" : "Keine Haltestelle");
    }
    repaint = false;
    return;
  }
  const Secs t = time(nullptr);
  memset(&now, 0, sizeof now);
  const int n = fetcherBoard(settings, t, scratch, SCRATCH, now.status);
  if (page && millis() - pageStart > PAGE_MS) page = 0;
  total = fillRows(now, scratch, n, settings, t, page);
  if (page && !now.n) total = fillRows(now, scratch, n, settings, t, page = 0);
  fillTitle(now, settings, berlinLocal(t));
  if (paceReport(now.title, sizeof now.title)) now.festive |= paceTesting();
  now.page = page;
  now.dark = dark;
  if (page) copyStr(now.title, "Danach", sizeof now.title);
  stageShow(now, settings, {scratch, n, t}, repaint, !wantedBacklight());
  repaint = false;
}

static void settingsSaved() {
  static bool inverted = !settings.invert;
  if (settings.invert != inverted) setInverted(inverted = settings.invert);
  fetcherConfigure(settings);
  page = 0;
  repaint = true;
}

static void enterBoard() {
  state = State::BOARD;
  static bool started = false;
  if (!started) {
    started = true;
    configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org", "ptbtime1.ptb.de");
    webBegin(settings, settingsSaved);
    fetcherConfigure(settings);
    fetcherBegin();
  }
  repaint = true;
  showBoard();
}

static void showInfo() {
  drawInfo(WiFi.localIP().toString().c_str(), HOSTNAME, WiFi.SSID().c_str(), wantedBacklight(), authEnabled());
  infoStart = millis();
}

void setup() {
  Serial.begin(115200);
  vTaskPrioritySet(nullptr, 2);  // pictures first: whatever is loading meanwhile gets the time in between
  otaBootCheck();
#ifdef CRASH_TEST
  abort();  // release test: proves the rollback
#endif
  Serial.printf("busanzeige %s\n", FW_VERSION);
  displayBegin();
  touchBegin();
  if (!loadSettings(settings)) {
    // never configured: fresh USB flash -> our current boards need inverted colors; after an OTA keep the old default
    settings.invert = !otaAfterUpdate();
    saveSettings(settings);
  }
  setInverted(settings.invert);
  state = State::BOARD;  // after a restart at night (update, power is back) the clock still runs: no bright flash
  updateBacklight();
  displayTheme(settings, darkActive(settings.look, isNight()));
  authBegin();

  WiFi.setHostname(HOSTNAME);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // powered by cable: answer the web page without delay
  WiFi.setAutoReconnect(true);
  bool ok = false;
  if (wifiHasSaved()) {
    drawMessage("Verbinde mit WLAN", wifiSavedSsid());
    wifiConnectSaved();
    for (uint32_t t = millis(); millis() - t < CONNECT_MS && !ok; delay(100)) ok = WiFi.status() == WL_CONNECTED;
  }
  if (ok) enterBoard();
  else state = State::WIFI_SETUP, wifiSetupStart(false);
}

static void keepOnline() {
  if (WiFi.status() == WL_CONNECTED) {
    offlineSince = 0;
    return;
  }
  if (!offlineSince) offlineSince = millis() | 1;
  // autoReconnect gives up after some disconnect reasons (e.g. router still booting)
  if (millis() - offlineSince > RECONNECT_MS && millis() - lastReconnect > RECONNECT_MS) {
    lastReconnect = millis();
    Serial.println("offline: reconnect");
    wifiConnectSaved();
  }
}

static void boardTapped(int y) {
  if (wantedBacklight() == 0) {  // the first tap at night only switches the light on
    awake = true;
    wokenAt = millis();
    return;
  }
  wokenAt = millis();
  if (stageBusy()) stageStop(), repaint = true;  // no waiting for the animation
  const bool more = total > (page + 1) * settings.look.rows;
  if (y < 35 || (!more && !page)) {  // title bar, or nothing to leaf through
    state = State::INFO;
    stageStop();
    updateBacklight();
    return showInfo();
  }
  page = more ? page + 1 : 0;
  pageStart = millis();
}

// Somebody taps the clock four times: that is no accident.
static bool secretSign(int x, int y) {
  static uint32_t last = 0;
  static int taps = 0;
  if (x < 240 || y >= 35) return taps = 0, false;
  taps = millis() - last < 1500 ? taps + 1 : 1;
  last = millis();
  return taps == 4 && !(taps = 0);
}

static void infoTapped(int x, int y) {
  static uint32_t passwordTap = 0;
  const InfoHit hit = infoHit(x, y, authEnabled());
  if (hit == InfoHit::WIFI) {
    state = State::WIFI_SETUP;
    wifiSetupStart(true);
  } else if (hit == InfoHit::PASSWORD) {  // whoever can touch the device may remove a forgotten password
    if (passwordTap && millis() - passwordTap < 5000) {
      authSetPassword("");
      passwordTap = 0;
      showInfo();
    } else {
      passwordTap = millis() | 1;
      button(164, 198, 148, 36, "Sicher? Ja", true);
    }
    infoStart = millis();
  } else if (hit == InfoHit::DIMMER || hit == InfoHit::BRIGHTER) {
    uint8_t& level = !isNight() ? settings.look.level : settings.look.nightLevel ? settings.look.nightLevel : wakeLevel;  // "off" stays off
    level = constrain(level + (hit == InfoHit::BRIGHTER ? 1 : -1), 1, BRIGHT_LEVELS);
    updateBacklight();
    drawBrightness(level);
    saveSettings(settings);
    infoStart = millis();  // keep the info screen open while adjusting
  } else {
    infoStart = millis() - INFO_MS - 1;  // anywhere else: back
  }
}

void loop() {
  int x, y;
  delay(1);  // the time in between
  paceMark("loop");
  // Answering the web page takes up to a quarter of a second, and a moving vehicle would stand still for that long. So the page waits
  // until it has stopped, or has left and the rows have moved up, which is less than this:
  constexpr uint32_t WEB_WAIT_MS = 4000;
  static uint32_t served = 0;
  if (!stageGliding() || millis() - served > WEB_WAIT_MS) webLoop(), served = millis();
  paceMark("web");
  updateBacklight();
  backlightLoop();
  if (state == State::WIFI_SETUP) {
    otaMarkHealthy();  // the setup screen works, so this version is usable
    const int r = wifiSetupLoop();
    if (r == SETUP_CONNECTED || r == SETUP_BACK) enterBoard();
    return;
  }

  keepOnline();
  // a version that runs 90 s without crashing is usable, even if the provider is down
  if (fetcherEver() || millis() > 90000) otaMarkHealthy();
  if (otaLoop(clockReady())) {  // repaint over a failed update screen
    repaint = true;
    if (state == State::INFO) infoStart = millis() - INFO_MS - 1;
  }

  bool tapped = touchGet(x, y);
  const bool found = tapped && secretSign(x, y);
  if (found) state = State::BOARD, repaint = true, tapped = false;
  if (state == State::BOARD) {
    if (tapped) boardTapped(y);
    static uint32_t lastTick = 0;
    paceMark("other");
    const bool done = state == State::BOARD && stageLoop(settings);
    paceMark("picture");
    if (state == State::BOARD && (tapped || done || repaint || millis() - lastTick >= 500)) {
      lastTick = millis();
      showBoard();
      paceMark("board");
    }
  } else {
    if (tapped) infoTapped(x, y);
    if (state == State::INFO && millis() - infoStart > INFO_MS) {
      state = State::BOARD;
      repaint = true;
    }
  }
  if (state != State::BOARD) paceMark(nullptr);
  if (found) stageSurprise();  // after the board is back
  fetcherPause(stageBusy());
}
