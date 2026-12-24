#include "store.h"
#include <Preferences.h>

bool loadSettings(Settings& s) {
  s = Settings{};
  Preferences p;
  p.begin("bus", true);
  const String core = p.isKey("cfg") ? p.getString("cfg", "") : String();
  const String look = p.isKey("look") ? p.getString("look", "") : String();
  p.end();
  if (!core.isEmpty()) settingsFromJson(core.c_str(), s);
  if (look.isEmpty() || !lookFromJson(look.c_str(), s.look)) {  // up to version 1.20 only the brightness was stored
    p.begin("disp", true);
    s.look.level = constrain(p.getInt("lvl", BRIGHT_LEVELS), 1, BRIGHT_LEVELS);
    p.end();
  }
#ifdef TEST_STOP
  if (s.count == 0)
    settingsFromJson(R"({"stops":[{"lid":"A=1@O=Kiel Dreiecksplatz@X=10131760@Y=54330030@U=100@L=9049014@p=1795480193@","name":"Kiel Dreiecksplatz","lines":[]}]})", s);
#endif
  return !core.isEmpty();
}

static bool put(Preferences& p, const char* key, const char* json, size_t n) {
  if (!n) return false;
  if (p.isKey(key) && p.getString(key, "") == json) return true;  // spares the flash
  return p.putString(key, json) > 0;
}

bool saveSettings(const Settings& s) {
  static char buf[CORE_JSON_LEN];
  Preferences p;
  p.begin("bus", false);
  bool ok = put(p, "cfg", buf, coreToJson(s, buf, sizeof buf));
  ok = put(p, "look", buf, lookToJson(s, buf, LOOK_JSON_LEN)) && ok;
  p.end();
  return ok;
}
