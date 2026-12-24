#pragma once
#include <cstddef>
#include <cstring>

// Reads exactly one HTTP response body, with Content-Length or chunked, so the connection can be used again.
// Source needs: size_t readSome(char* buf, size_t max), blocking, 0 = closed or timed out.
// Has the read()/readBytes() that ArduinoJson expects of an input.
template <class Source>
class BodyReader {
  Source& src;
  long left;          // bytes left in the body or the current chunk
  bool chunked, first = true, done = false, broken = false;
  char buf[512];
  size_t at = 0, have = 0;

  int raw() {
    char c;
    return src.readSome(&c, 1) == 1 ? static_cast<unsigned char>(c) : -1;
  }
  bool nextChunk() {
    if (!first && (raw() != '\r' || raw() != '\n')) return false;
    first = false;
    long size = 0;
    int digits = 0;
    bool ext = false;
    for (int c; (c = raw()) != '\n';) {
      if (c < 0) return false;
      const int low = c | 0x20;
      if (c == ';') ext = true;
      if (ext || c == '\r' || c == ' ') continue;
      if (++digits > 7) return false;
      if (c >= '0' && c <= '9') size = size * 16 + c - '0';
      else if (low >= 'a' && low <= 'f') size = size * 16 + low - 'a' + 10;
      else return false;
    }
    if (!digits) return false;
    if (size) return left = size, true;
    for (int len = 0, c; (c = raw()) >= 0;) {  // trailer lines up to an empty one
      if (c == '\r') continue;
      if (c != '\n') len++;
      else if (!len) return done = true;
      else len = 0;
    }
    return false;
  }
  bool fill() {
    if (at < have) return true;
    if (done || broken) return false;
    if (!left) {
      if (!chunked) return done = true, false;
      if (!nextChunk()) return broken = true, false;
      if (done) return false;
    }
    at = 0;
    have = src.readSome(buf, size_t(left) < sizeof buf ? size_t(left) : sizeof buf);
    if (!have) return broken = true, false;
    left -= long(have);
    return true;
  }

 public:
  BodyReader(Source& s, long length) : src(s), left(length < 0 ? 0 : length), chunked(length < 0) {}  // -1 = chunked
  int read() { return fill() ? static_cast<unsigned char>(buf[at++]) : -1; }
  size_t readBytes(char* out, size_t n) {
    size_t got = 0;
    while (got < n && fill()) {
      size_t k = have - at < n - got ? have - at : n - got;
      memcpy(out + got, buf + at, k);
      at += k, got += k;
    }
    return got;
  }
  bool failed() const { return broken; }
  bool finish() {  // skips the rest; true = the next response starts right after it
    while (fill()) at = have;
    return done && !broken;
  }
};
