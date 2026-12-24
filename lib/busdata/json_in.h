#pragma once
#include <ArduinoJson.h>

// A JSON text that arrives piece by piece. Long lists are read one entry at a time: 100 departures in one JsonDocument
// need more memory than the chip has left beside an encrypted connection.
class JsonIn {
  int held = -1;  // one character that was read too early
  int next();     // skips spaces
  void skip();    // to the end of a value
  bool name(char* out, size_t size);

 protected:
  virtual size_t more(char* out, size_t n) = 0;  // blocking, 0 = end

 public:
  virtual ~JsonIn() {}
  virtual bool broken() { return false; }  // the text ended before it should
  int read();                              // these two are what ArduinoJson expects of an input
  size_t readBytes(char* out, size_t n);
  bool find(const char* key);              // goes on behind "key": wherever it comes next; false = not in the rest
  bool get(JsonDocument& doc, JsonDocument& filter);
  // Calls f for each entry of the array that comes next, with a filter for one entry. false = no array, or it broke off
  template <class F>
  bool each(JsonDocument& filter, F f) {
    if (next() != '[') return false;
    int c = next();
    if (c == ']') return true;
    held = c;
    JsonDocument entry;
    do {
      if (!get(entry, filter)) return false;
      f(entry.as<JsonObject>());
    } while ((c = next()) == ',');
    return c == ']';
  }
  // Calls f with the name of each member of the object that comes next; f reads its value or returns false to skip it.
  template <class F>
  bool members(F f) {
    if (next() != '{') return false;
    int c = next();
    if (c == '}') return true;
    held = c;
    do {
      char key[16];
      if (!name(key, sizeof key)) return false;
      if (!f(static_cast<const char*>(key))) skip();
    } while ((c = next()) == ',');
    return c == '}';
  }
};
