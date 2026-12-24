#pragma once
#include <Arduino.h>
#include <functional>
#include <map>

enum HTTPMethod { HTTP_GET, HTTP_POST };
#define CONTENT_LENGTH_UNKNOWN (size_t(-1))

struct SimRequest {
  int fd = -1;
  HTTPMethod method = HTTP_GET;
  std::string path;
  std::map<std::string, std::string> headers;  // lower case names
  std::map<std::string, std::string> args;     // query args; the body is "plain"
};

class WebServer {
  using Handler = std::function<void()>;
  std::map<std::pair<std::string, HTTPMethod>, Handler> routes;
  Handler notFound;
  SimRequest req;
  std::string extra, body, type;
  bool streaming = false;
  size_t expected = 0;
  int code = 200;

 public:
  explicit WebServer(int) {}
  void on(const char* path, HTTPMethod m, Handler h) { routes[{path, m}] = h; }
  void onNotFound(Handler h) { notFound = h; }
  void collectHeaders(const char**, int) {}
  void begin();
  void handleClient();
  HTTPMethod method() { return req.method; }
  bool hasArg(const char* k) { return req.args.count(k); }
  String arg(const char* k) { return hasArg(k) ? req.args[k] : std::string(); }
  String header(const char* k);
  void sendHeader(const char* k, const char* v) { extra += std::string(k) + ": " + v + "\r\n"; }
  void setContentLength(size_t n) { streaming = true, expected = n; }
  void send(int code, const char* type, const String& body);
  void send_P(int code, const char* type, const char* body) { send(code, type, body); }
  void sendContent(const char* b, size_t n);  // an empty piece ends the answer
  void sendContent(const String& s) { sendContent(s.data(), s.size()); }
};
