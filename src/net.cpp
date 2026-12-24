#include "net.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <esp_heap_caps.h>
#include "body_reader.h"

static std::mutex busy;
static WiFiClientSecure tls;
static HTTPClient http;

struct TlsSource {
  size_t readSome(char* buf, size_t max) {
    for (uint32_t t = millis(); millis() - t < 8000; delay(2)) {
      const int n = tls.available();
      if (n > 0) {
        const int got = tls.read(reinterpret_cast<uint8_t*>(buf), min(size_t(n), max));
        return got > 0 ? got : 0;
      }
      if (!tls.connected()) return 0;
    }
    return 0;
  }
};

struct Answer : JsonIn {
  BodyReader<TlsSource>& body;
  explicit Answer(BodyReader<TlsSource>& b) : body(b) {}
  size_t more(char* out, size_t n) override { return body.readBytes(out, n); }
  bool broken() override { return body.failed(); }
};

static int request(const char* url, const char* postBody) {
  static const char* wanted[] = {"Transfer-Encoding"};
  for (int attempt = 0;; attempt++) {
    const bool reused = tls.connected();
    if (!http.begin(tls, url)) return -1;
    http.collectHeaders(wanted, 1);
    int code;
    if (postBody) {
      http.addHeader("Content-Type", "application/json");
      code = http.POST(postBody);
    } else {
      code = http.GET();
    }
    if (code > 0) return code;
    http.end();
    tls.stop();
    // the server may have closed the idle connection in the meantime: that deserves one fresh try
    if (!reused || attempt) return code;
  }
}

bool httpRead(const char* url, const char* postBody, const std::function<bool(JsonIn&)>& use) {
  std::lock_guard<std::mutex> l(busy);
  tls.setInsecure();  // public timetable data; avoids bricking on certificate rotation
  tls.setHandshakeTimeout(8);  // core default is 120 s
  http.setReuse(true);
  http.setConnectTimeout(5000);
  http.setTimeout(8000);
  const int code = request(url, postBody);
  bool ok = false;
  if (code == 200) {
    String encoding = http.header("Transfer-Encoding");
    encoding.toLowerCase();
    TlsSource source;
    const bool chunked = encoding == "chunked";
    const bool endless = !chunked && http.getSize() < 0;  // body without a length ends with the connection
    BodyReader<TlsSource> body(source, chunked ? -1 : endless ? 0x7FFFFFFF : http.getSize());
    Answer answer(body);
    ok = use(answer);
    if (!ok) Serial.printf("bad answer, heap=%u\n", freeHeap());
    if (!ok || endless || !body.finish()) tls.stop();
  } else {
    Serial.printf("http %d %s\n", code, url);
    tls.stop();
  }
  http.end();
  return ok;
}

bool httpJson(const char* url, const char* postBody, JsonDocument& filter, JsonDocument& doc) {
  return httpRead(url, postBody, [&](JsonIn& in) { return in.get(doc, filter); });
}

unsigned freeHeap() { return heap_caps_get_free_size(MALLOC_CAP_8BIT); }
unsigned leastHeap() { return heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT); }
unsigned largestBlock() { return heap_caps_get_largest_free_block(MALLOC_CAP_8BIT); }

std::unique_lock<std::mutex> netPause() {
  std::unique_lock<std::mutex> l(busy);
  tls.stop();
  return l;
}

String urlEncode(const char* s) {
  static const char* hex = "0123456789ABCDEF";
  String out;
  for (; *s; s++) {
    unsigned char c = *s;
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') out += char(c);
    else out += '%', out += hex[c >> 4], out += hex[c & 15];
  }
  return out;
}
