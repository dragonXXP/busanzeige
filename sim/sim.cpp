// Runs the real firmware on the PC or Mac: http://localhost:8032/sim shows the display (click = touch) and the settings page.
// Replaced here: display/touch hardware, WLAN, NVS, OTA. Everything else is the code from src/.
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WiFi.h>
#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>
#include <winhttp.h>
#include <process.h>
#undef min
#undef max
#undef IDLE
#undef NO_DATA
#define execv _execv
static int sockRead(int s, char* b, int n) { return recv(s, b, n, 0); }
static int sockWrite(int s, const char* b, int n) { return send(s, b, n, 0); }
static void sockClose(int s) { closesocket(s); }
#else
#include <arpa/inet.h>
#include <curl/curl.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/socket.h>
#include <unistd.h>
static int sockRead(int s, char* b, int n) { return int(read(s, b, n)); }
static int sockWrite(int s, const char* b, int n) { return int(write(s, b, n)); }
static void sockClose(int s) { close(s); }
#endif
#include <atomic>
#include <chrono>
#include <deque>
#include <fstream>
#include <mutex>
#include <random>
#include <sstream>
#include <thread>
#include "display.h"
#include "ota.h"
#include "page.h"
#include "touch.h"

void setup();
void loop();

SimSerial Serial;
SimEsp ESP;
SimWifi WiFi;

static char** args;
static std::atomic<bool> online{true}, webUp{false};
static std::atomic<int> backlight{255}, touchAt{-1};
static std::mutex queueLock;
static std::deque<SimRequest> queue;  // requests waiting for the firmware's handleClient()

// --- time, restart ---
uint32_t millis() {
  static const auto start = std::chrono::steady_clock::now();
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
}
void delay(uint32_t ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
void configTzTime(const char*, const char*, const char*) {}  // the PC knows the time
uint32_t esp_random() { return std::random_device{}(); }
void ledcWrite(int, int duty) { backlight = duty; }
void SimEsp::restart() {
  Serial.println("--- Neustart ---");
  execv(args[0], args);
  perror("execv");
  exit(1);
}

// --- WLAN ---
int SimWifi::status() { return online && !ssid.empty() ? WL_CONNECTED : WL_DISCONNECTED; }
static const char* NETS[] = {"Simulator (offen)", "Simulator mit Passwort", "Nachbar"};
int SimWifi::scanNetworks() { return delay(500), online ? 3 : 0; }
String SimWifi::SSID(int i) { return NETS[i]; }

// --- touch ---
void touchBegin() {}
bool touchGet(int& x, int& y) {
  int t = touchAt.exchange(-1);
  if (t < 0) return false;
  x = t % 320, y = t / 320;
  return true;
}

// --- NVS ---
// SIM_PORT=8033 starts another one next to it, with settings of its own
static const std::string PORT = getenv("SIM_PORT") ? getenv("SIM_PORT") : "8032";
static const std::string NVS_FILE = PORT == "8032" ? ".pio/sim-nvs.json" : ".pio/sim-nvs-" + PORT + ".json";
static JsonDocument& nvs() {
  static JsonDocument d;
  static bool loaded = false;
  if (!loaded) {
    std::ifstream f(NVS_FILE);
    if (f) deserializeJson(d, f);
    loaded = true;
  }
  return d;
}
static void nvsSave() {
  std::ofstream f(NVS_FILE);
  serializeJson(nvs(), f);
}
void Preferences::clear() { nvs().remove(ns), nvsSave(); }
bool Preferences::isKey(const char* k) { return !nvs()[ns][k].isNull(); }
String Preferences::getString(const char* k, const char* def) { return nvs()[ns][k] | def; }
size_t Preferences::getString(const char* k, char* buf, size_t len) { return snprintf(buf, len, "%s", nvs()[ns][k] | ""); }
size_t Preferences::putString(const char* k, const char* v) { return nvs()[ns][k] = std::string(v), nvsSave(), strlen(v); }
int Preferences::getInt(const char* k, int def) { return nvs()[ns][k] | def; }
void Preferences::putInt(const char* k, int v) { nvs()[ns][k] = v, nvsSave(); }

// --- OTA: not simulated, always "up to date" ---
static OtaStatus ota = {OtaState::IDLE, "", ""};
void otaBootCheck() {}
bool otaAfterUpdate() { return false; }
void otaMarkHealthy() {}
const OtaStatus& otaStatus() { return ota; }
void otaRequestCheck() { ota = {OtaState::UP_TO_DATE, FW_VERSION, ""}; }
bool otaLoop(bool) { return false; }
const char* otaStateName(OtaState s) { return s == OtaState::UP_TO_DATE ? "up_to_date" : "idle"; }

// --- outgoing HTTP ---
#ifdef _WIN32
static long fetchUrl(const std::string& url, const std::string& type, const char* post, long connectMs, long timeoutMs, std::string& out) {
  const std::wstring w(url.begin(), url.end());
  wchar_t host[256], path[2048];
  URL_COMPONENTS u{};
  u.dwStructSize = sizeof u;
  u.lpszHostName = host, u.dwHostNameLength = 256, u.lpszUrlPath = path, u.dwUrlPathLength = 2048;
  if (!WinHttpCrackUrl(w.c_str(), 0, 0, &u)) return -1;
  static HINTERNET session = WinHttpOpen(L"busanzeige-sim", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0);
  HINTERNET c = WinHttpConnect(session, host, u.nPort, 0);
  HINTERNET r = WinHttpOpenRequest(c, post ? L"POST" : L"GET", path, nullptr, nullptr, nullptr, u.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);
  WinHttpSetTimeouts(r, connectMs, connectMs, timeoutMs, timeoutMs);
  const std::wstring head = type.empty() ? L"" : L"Content-Type: " + std::wstring(type.begin(), type.end());
  const DWORD n = post ? DWORD(strlen(post)) : 0;
  long code = -1;
  if (WinHttpSendRequest(r, head.empty() ? nullptr : head.c_str(), DWORD(-1), const_cast<char*>(post), n, n, 0) && WinHttpReceiveResponse(r, nullptr)) {
    DWORD status = 0, len = sizeof status, got = 0;
    WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &status, &len, nullptr);
    code = long(status);
    char buf[16384];
    while (WinHttpReadData(r, buf, sizeof buf, &got) && got) out.append(buf, got);
  } else {
    Serial.printf("winhttp: %lu\n", GetLastError());
  }
  WinHttpCloseHandle(r), WinHttpCloseHandle(c);
  return code;
}
#else
static long fetchUrl(const std::string& url, const std::string& type, const char* post, long connectMs, long timeoutMs, std::string& out) {
  long code = -1;
  CURL* c = curl_easy_init();
  curl_slist* h = type.empty() ? nullptr : curl_slist_append(nullptr, ("Content-Type: " + type).c_str());
  curl_easy_setopt(c, CURLOPT_URL, url.c_str());
  curl_easy_setopt(c, CURLOPT_HTTPHEADER, h);
  if (post) curl_easy_setopt(c, CURLOPT_POSTFIELDS, post);
  curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT_MS, connectMs);
  curl_easy_setopt(c, CURLOPT_TIMEOUT_MS, connectMs + timeoutMs);
  curl_easy_setopt(c, CURLOPT_WRITEDATA, &out);
  curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, +[](char* p, size_t s, size_t n, void* o) {
    static_cast<std::string*>(o)->append(p, s * n);
    return s * n;
  });
  CURLcode r = curl_easy_perform(c);
  if (r == CURLE_OK) curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
  else Serial.printf("curl: %s\n", curl_easy_strerror(r));
  curl_slist_free_all(h);
  curl_easy_cleanup(c);
  return code;
}
#endif
int HTTPClient::request(const char* post) {
  if (!online) return -1;
  client->stop();
  client->open = true;
  return int(fetchUrl(url, contentType, post, connectMs, timeoutMs, client->data));
}

// --- incoming HTTP ---
static void reply(int fd, int code, const char* type, const std::string& body, const std::string& extra = "") {
  std::string out = "HTTP/1.1 " + std::to_string(code) + " -\r\nContent-Type: " + type + "\r\nContent-Length: " +
                    std::to_string(body.size()) + "\r\nConnection: close\r\n" + extra + "\r\n" + body;
  for (size_t n = 0; n < out.size();) {
    int k = sockWrite(fd, out.data() + n, int(out.size() - n));
    if (k <= 0) break;
    n += k;
  }
  sockClose(fd);
}

static std::string urlDecode(const std::string& s) {
  std::string out;
  for (size_t i = 0; i < s.size(); i++) {
    if (s[i] == '%' && i + 2 < s.size()) out += char(strtol(s.substr(i + 1, 2).c_str(), nullptr, 16)), i += 2;
    else out += s[i] == '+' ? ' ' : s[i];
  }
  return out;
}

static bool readRequest(SimRequest& r) {
#ifdef _WIN32
  DWORD tv = 5000;  // browsers open spare connections that never send anything
#else
  timeval tv{5, 0};
#endif
  setsockopt(r.fd, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&tv), sizeof tv);
  std::string in;
  char buf[4096];
  size_t end = std::string::npos, len = 0;
  while (end == std::string::npos || in.size() < end + 4 + len) {
    int n = sockRead(r.fd, buf, sizeof buf);
    if (n <= 0 || in.size() > 100000) return false;
    in.append(buf, n);
    if (end != std::string::npos || (end = in.find("\r\n\r\n")) == std::string::npos) continue;
    std::istringstream head(in.substr(0, end));
    std::string line, method, target;
    head >> method >> target;
    r.method = method == "POST" ? HTTP_POST : HTTP_GET;
    while (std::getline(head, line)) {
      size_t colon = line.find(": ");
      if (colon == std::string::npos) continue;
      std::string v = line.substr(colon + 2), k = line.substr(0, colon);
      while (!v.empty() && v.back() == '\r') v.pop_back();
      for (char& c : k) c = char(tolower(static_cast<unsigned char>(c)));
      r.headers[k] = v;
      if (!strncasecmp(line.c_str(), "Content-Length:", 15)) len = strtoul(v.c_str(), nullptr, 10);
    }
    size_t q = target.find('?');
    r.path = target.substr(0, q);
    std::istringstream query(q == std::string::npos ? "" : target.substr(q + 1));
    while (std::getline(query, line, '&')) {
      size_t eq = line.find('=');
      r.args[urlDecode(line.substr(0, eq))] = eq == std::string::npos ? "" : urlDecode(line.substr(eq + 1));
    }
  }
  r.args["plain"] = in.substr(end + 4, len);
  return true;
}

static void handleConnection(int fd) {
  SimRequest r;
  r.fd = fd;
  if (!readRequest(r)) return void(sockClose(fd));
  auto num = [&](const char* k, int hi) { return constrain(atoi(r.args[k].c_str()), 0, hi); };
  if (r.path == "/sim") return reply(fd, 200, "text/html; charset=utf-8", SIM_PAGE);
  if (r.path == "/sim/fb") {
    std::vector<uint16_t> px = tft.px;
    if (!tft.inverted)  // like our current boards: the panel shows a negative unless "Farben umkehren" is on
      for (uint16_t& p : px) p = ~p;
    return reply(fd, 200, "application/octet-stream", std::string(reinterpret_cast<char*>(px.data()), px.size() * 2),
                 "X-Backlight: " + std::to_string(backlight) + "\r\nX-Online: " + (online ? "1" : "0") + "\r\n");
  }
  if (r.path == "/sim/touch" && r.method == HTTP_POST) return touchAt = num("y", 239) * 320 + num("x", 319), reply(fd, 204, "text/plain", "");
  if (r.path == "/sim/wifi" && r.method == HTTP_POST) return online = num("on", 1), reply(fd, 204, "text/plain", "");
  if (!webUp)  // the firmware starts its web server only once it is connected
    return reply(fd, 503, "text/html; charset=utf-8", "<meta http-equiv=refresh content=1><p>Noch nicht im WLAN. Links ein Netzwerk antippen.");
  std::lock_guard<std::mutex> l(queueLock);
  queue.push_back(r);
}

void WebServer::begin() { webUp = true; }
void WebServer::handleClient() {
  {
    std::lock_guard<std::mutex> l(queueLock);
    if (queue.empty()) return;
    req = queue.front();
    queue.pop_front();
  }
  auto it = routes.find({req.path, req.method});
  it != routes.end() ? it->second() : notFound();
}
String WebServer::header(const char* k) {
  std::string low = k;
  for (char& c : low) c = char(tolower(static_cast<unsigned char>(c)));
  return req.headers.count(low) ? req.headers[low] : std::string();
}
void WebServer::send(int c, const char* t, const String& b) {
  if (streaming) return code = c, type = t, body = b, void();
  reply(req.fd, c, t, b, extra);
  extra.clear();
}
void WebServer::sendContent(const char* b, size_t n) {
  if (n && body.append(b, n).size() < expected) return;
  streaming = false;
  reply(req.fd, code, type.c_str(), body, extra);
  extra.clear();
}

int main(int, char** argv) {
  args = argv;
#ifdef _WIN32
  WSADATA wsa;
  WSAStartup(MAKEWORD(2, 2), &wsa);
  SetConsoleOutputCP(CP_UTF8);
  int s = int(socket(AF_INET, SOCK_STREAM, 0));
  SetHandleInformation(reinterpret_cast<HANDLE>(SOCKET(s)), HANDLE_FLAG_INHERIT, 0);  // frees the port when ESP.restart() starts anew
#else
  signal(SIGPIPE, SIG_IGN);  // browser closed the tab mid-response
  curl_global_init(CURL_GLOBAL_DEFAULT);
  int s = socket(AF_INET, SOCK_STREAM, 0), yes = 1;
  setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
  fcntl(s, F_SETFD, FD_CLOEXEC);  // frees the port when ESP.restart() re-executes the program
#endif
  sockaddr_in a{};
  a.sin_family = AF_INET;
  a.sin_port = htons(atoi(PORT.c_str()));
  a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  // only this computer
  if (bind(s, reinterpret_cast<sockaddr*>(&a), sizeof a) || listen(s, 16)) return perror(("Port " + PORT).c_str()), 1;
  std::thread([s] {
    for (;;) {
      int fd = int(accept(s, nullptr, nullptr));
      if (fd >= 0) std::thread(handleConnection, fd).detach();
    }
  }).detach();
  Serial.printf("Simulator: http://localhost:%s/sim  (beenden: Strg+C)\n", PORT.c_str());
  setup();
  for (;;) loop(), delay(5);
}
