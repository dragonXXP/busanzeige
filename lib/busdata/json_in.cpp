#include "json_in.h"

int JsonIn::read() {
  char c;
  return readBytes(&c, 1) ? static_cast<unsigned char>(c) : -1;
}

size_t JsonIn::readBytes(char* out, size_t n) {
  if (held < 0 || !n) return more(out, n);
  *out = char(held);
  held = -1;
  return 1 + (n > 1 ? more(out + 1, n - 1) : 0);
}

int JsonIn::next() {
  int c;
  do c = read();
  while (c == ' ' || c == '\n' || c == '\r' || c == '\t');
  return c;
}

// Inside a text quotes are escaped, so "key" with a colon behind it is always a name.
bool JsonIn::find(const char* key) {
  for (int c = read(); c >= 0;) {
    if (c != '"') {
      c = read();
      continue;
    }
    const char* k = key;
    while ((c = read()) >= 0 && *k && c == *k) k++;
    if (*k || c != '"') continue;
    if ((c = next()) == ':') return true;
  }
  return false;
}

bool JsonIn::name(char* out, size_t size) {
  if (next() != '"') return false;
  size_t n = 0;
  for (int c; (c = read()) != '"';) {
    if (c < 0) return false;
    if (n + 1 < size) out[n++] = char(c);
  }
  out[n] = 0;
  return next() == ':';
}

void JsonIn::skip() {
  int depth = 0;
  for (int c; (c = read()) >= 0;) {
    if (c == '"') {
      while ((c = read()) >= 0 && c != '"')
        if (c == '\\') read();
    } else if (c == '{' || c == '[') {
      depth++;
    } else if (!depth && (c == ',' || c == '}' || c == ']')) {
      held = c;  // belongs to whatever is around it
      return;
    } else if (c == '}' || c == ']') {
      depth--;
    }
  }
}

bool JsonIn::get(JsonDocument& doc, JsonDocument& filter) {
  return !deserializeJson(doc, *this, DeserializationOption::Filter(filter));
}
