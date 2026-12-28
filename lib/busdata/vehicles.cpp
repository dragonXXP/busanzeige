#include "vehicles.h"
#include <algorithm>
#include <cstring>
#include "providers.h"

// --- who drives ---
Kind kindOf(const char* product, int cls) {
  char p[32];
  copyStr(p, product ? product : "", sizeof p);
  for (size_t n = strlen(p); n && p[n - 1] == ' ';) p[--n] = 0;  // Berlin: "U       "
  auto has = [p](const char* w) { return strstr(p, w) != nullptr; };
  auto is = [p](const char* w) { return !strcmp(p, w); };
  if (has("chwebebahn")) return Kind::HANGING;
  if (has("Gelenkbus")) return Kind::LONG_BUS;
  if (has("axi") || is("AST") || is("ALT") || cls == 10) return Kind::TAXI;
  if (has("bus") || has("Bus") || has("ersatz") || is("Niederflur") || (cls >= 5 && cls <= 7) || cls == 17 || cls == 19) return Kind::BUS;
  if (has("Straßenbahn") || has("strab") || has("Tram") || has("Stadtbahn") || cls == 3 || cls == 4) return Kind::TRAM;
  if (has("U-Bahn") || is("U") || cls == 2) return Kind::METRO;
  if (has("S-Bahn") || is("S") || cls == 1) return Kind::SBAHN;
  if (has("Fähr") || has("Schiff") || has("Katamaran") || is("F") || cls == 9) return Kind::FERRY;
  if (has("nterc") || has("uroc") || is("ICE") || is("IC") || is("EC") || (cls >= 14 && cls <= 16)) return Kind::FAST;
  if (has("egional") || has("Zug") || is("RE") || is("RB") || cls == 13 || cls == 0) return Kind::TRAIN;
  return Kind::OTHER;
}

enum Op : uint8_t {
  OP_NONE, OP_VBK, OP_AVG, OP_DVB, OP_CVAG, OP_CBC, OP_DB, OP_DBFV, OP_NX, OP_BOGESTRA, OP_RUHRBAHN, OP_RHEINBAHN, OP_WSW, OP_DSW, OP_DVG,
  OP_BVG, OP_SBAHN_BERLIN, OP_EVAG, OP_JENA, OP_KVG, OP_SVG, OP_ERIXX, OP_FLIX,
  OP_HOCHBAHN, OP_VHH, OP_SBAHN_HAMBURG
};
struct OpName {
  uint8_t op;
  const char* start;  // of the code (EFA) or the name (HAFAS)
};
static const OpName OPS[] = {
    {OP_VBK, "VBK"}, {OP_AVG, "AVG"}, {OP_DVB, "DVB"}, {OP_CVAG, "CVAG"}, {OP_CBC, "CBC"}, {OP_DBFV, "DBFV"}, {OP_DBFV, "DB Fern"},
    {OP_DB, "DB"}, {OP_NX, "NX"}, {OP_BOGESTRA, "BGS"}, {OP_RUHRBAHN, "EV-"}, {OP_RUHRBAHN, "Ruhrbahn"}, {OP_RHEINBAHN, "RBG"},
    {OP_WSW, "WSW"}, {OP_DSW, "DSW"}, {OP_DVG, "DVG"}, {OP_BVG, "Berliner Verkehrs"}, {OP_SBAHN_BERLIN, "S-Bahn Berlin"},
    {OP_EVAG, "Erfurter Verkehrs"}, {OP_JENA, "Jenaer Nahverkehr"}, {OP_KVG, "Kieler Verkehrs"}, {OP_SVG, "Sylter Verkehrs"},
    {OP_ERIXX, "erixx"}, {OP_FLIX, "FLX"}, {OP_FLIX, "FlixTrain"},
    {OP_HOCHBAHN, "Hamburger Hochbahn"}, {OP_VHH, "Verkehrsbetriebe Hamburg"}, {OP_SBAHN_HAMBURG, "S-Bahn Hamburg"},
};
uint8_t operatorOf(const char* code, const char* name) {
  for (const char* text : {code, name})
    for (const OpName& o : OPS)
      if (text && !strncmp(text, o.start, strlen(o.start))) return o.op;
  return OP_NONE;
}

// Plan, from tail to nose:
//   | flat tail   ( modern tail   { older tail   [ high-floor tail   b bus tail   m metro tail   t train tail
//   ) modern nose } older nose    ] high-floor nose   > bus nose   M metro nose   T train nose   I ICE nose   s suspended nose
//   w window  W two windows  D double door  d single door  J joint  X line number  o bogie here  O bus wheel here  P pantograph here
//   r coloured field behind the cab   Y a ferry, V a van (complete pictures)
constexpr uint32_t DARK = 0x20262B, SMOKED = 0x3A4046;  // windscreens and black window bands, dark doors
static const char LONG_ONEWAY[] = "|wDoDwPJwDowJwDoDwX)";  // 37 m, doors on one side only
static const char LONG_TRAM[] = "(oDwJwDoPJwDwJwDoX)";
static const char MID_TRAM[] = "(owDwJwDowPwJwDwoX)";
static const char HIGH_TRAM[] = "[owDwowPDJoJwDwowDwoX]";
static const char B_CAR[] = "[oDwowDwJoJwDwoPwDwoX]";
static const char BUS[] = "bOwDwwDwOX>";
static const char LONG_BUS[] = "bwOwDwJwDwOwwDwOX>";
static const char METRO[] = "mowDwDwoJowDwDwoXM";
static const char TRAIN[] = "toDwwJowPDwJowwDoXT";

// Colours after photos, as the vehicles looked at the end of 2026
static const Car CARS[] = {
    // Karlsruhe
    {"net2012", "NET 2012 (Citylink)", LONG_ONEWAY, 0xFBBF12, 0xD3202A, DARK, DARK, SMOKED, 0x5A6268, {.rim = 0xFBBF12}},
    {"gt8n", "GT8-70D/N", "{oDwJwDwPJoJwDwJwDoX}", 0xF5C82D, 0x5A6268, DARK, DARK, 0xF5C82D, 0x8D9499, {.trim = 0xCE2029}},
    {"gt6n", "GT6-70D/N", "{owDwPJwoDwJwDwoX}", 0xF5C82D, 0x5A6268, DARK, DARK, 0xF5C82D, 0x8D9499, {.trim = 0xCE2029}},
    {"gt8c", "GT8-100C/2S", HIGH_TRAM, 0xFBB615, 0xCE2029, 0xFBB615, DARK, 0xFBB615, 0x8D9499, {.trim = 0xCE2029}},
    {"gt8m", "GT8-100D/2S-M", HIGH_TRAM, 0xFBB615, 0xCE2029, 0xFBB615, DARK, 0xFBB615, 0xB9BFC2, {.trim = 0xCE2029}},
    {"et2010", "ET 2010 (Flexity Swift)", LONG_TRAM, 0xF9A01B, 0xD3202A, DARK, DARK, 0xF9A01B, 0x4A4F54, {}},
    {"tramtrain", "TramTrain (TT-NF/2S)", "(oDwDwwJoPDowJwDwDwoX)", 0xFBBF12, 0x8E1B22, 0xFBBF12, DARK, SMOKED, 0x4A4F54, {}},
    {"vbk-bus", "Bus der VBK", BUS, 0xDDE0E2, 0x8E959A, DARK, DARK, 0x59626A, 0xDDE0E2, {}},
    {"bwegt", "bwegt-Regionalzug", TRAIN, 0xE4E8EB, 0x3A4046, DARK, DARK, 0xFFD400, 0x8D9499, {}},
    // Dresden, Chemnitz
    {"dvb-tram", "Straßenbahn Dresden (NGT)", LONG_TRAM, 0xFDC300, 0xE9B200, DARK, DARK, 0xFDC300, 0xE9B200, {}},
    {"dvb-bus", "Bus Dresden", LONG_BUS, 0xFDC300, 0xE0A800, DARK, DARK, SMOKED, 0xFDC300, {}},
    {"cvag-tram", "ForCity Classic Chemnitz", LONG_TRAM, 0x1F95D6, 0x1878B0, DARK, DARK, SMOKED, 0x9AA1A6, {.sill = 0xE8EDF0, .rim = 0xE8EDF0}},
    {"cvag-bus", "Bus Chemnitz", LONG_BUS, 0x2F86D8, 0x2670B8, DARK, DARK, SMOKED, 0xFFD000, {}},
    {"c-bahn", "Chemnitz Bahn (Citylink)", LONG_TRAM, 0xE4E8EB, 0xC3C9CD, DARK, DARK, SMOKED, 0x0B8A5A, {.trim = 0xCF1A2C, .rim = 0xCF1A2C, .chin = 0xCF1A2C}},
    // Rhine and Ruhr
    {"nf2", "Straßenbahn Essen (NF2)", MID_TRAM, 0xFFD400, 0xE8B900, DARK, DARK, 0xFFD400, 0xE8B900, {}},
    {"essen-u", "Stadtbahn Essen", B_CAR, 0xFFD400, 0xE8B900, 0xFFD400, DARK, 0xFFD400, 0x8D9499, {}},
    {"variobahn", "Variobahn Bochum", MID_TRAM, 0xE4E8EB, 0x2D7FC1, DARK, DARK, SMOKED, 0xBFC5C9, {.mark = 0xD3202A}},
    {"tango", "Tango Bochum (U35)", "[oDwwPDwoJowDwwDwoX]", 0xE4E8EB, 0xB9BFC4, DARK, DARK, SMOKED, 0x4A4F54, {.mark = 0xD3202A}},
    {"nf8", "Straßenbahn Düsseldorf (NF)", "(owDwJwDowPwJwDworX)", 0xC9CED2, 0x9FA6AB, DARK, DARK, SMOKED, 0xAEB5BA, {.panel = 0xE2001A}},
    {"hf6", "Stadtbahn Düsseldorf (HF6)", "[oDwwPDwoJowDwwDworX]", 0xC9CED2, 0x9FA6AB, DARK, DARK, SMOKED, 0xAEB5BA, {.panel = 0xE2001A}},
    {"b-wagen", "Stadtbahnwagen B", B_CAR, 0xE4E7E9, 0xD3202A, 0xE4E7E9, DARK, 0xD5DADD, 0xC8202A, {.sill = 0xD3202A, .chin = 0xD3202A}},
    {"ngt8", "Stadtbahn Dortmund (NGT8)", "(oDwwJowPDwoJwDwoX)", 0xE4E7E9, 0xD3202A, DARK, DARK, SMOKED, 0xC8202A, {}},
    {"bonn", "Stadtbahn Bonn", B_CAR, 0xE8EAEC, 0xD3202A, 0xD3202A, DARK, 0xE8EAEC, 0xC8202A, {.rim = 0xE8EAEC, .chin = 0xD3202A}},
    {"dvg", "Straßenbahn Duisburg", MID_TRAM, 0xE6E9EB, 0xD3202A, DARK, DARK, 0xE6E9EB, 0xC8202A, {}},
    {"schwebebahn", "Schwebebahn Wuppertal", "SwDwwJwDwDwJwDwXs", 0x9CCBE8, 0x7FA6C0, DARK, DARK, 0x9CCBE8, 0x6F93AC, {}},
    // Erfurt, Jena
    {"tramlink", "Tramlink Erfurt", MID_TRAM, 0xE4E7E9, 0xC3C9CD, DARK, DARK, SMOKED, 0xA50F28, {.sill = 0xC8102E, .rim = 0xA50F28}},
    {"lichtbahn", "Lichtbahn Jena", LONG_TRAM, 0xE4E8EB, 0xCFD5D9, 0x1A2440, DARK, SMOKED, 0xE4E8EB, {.trim = 0x1A2440, .belt = 0x1F3FA8, .mark = 0xE8772E}},
    // Berlin
    {"flexity", "Flexity Berlin", LONG_TRAM, 0xF6D615, 0xE0BC00, 0xF6D615, DARK, SMOKED, 0xE9ECEE, {}},
    {"bvg-u", "U-Bahn Berlin", METRO, 0xF6D615, 0xE0BC00, 0xF6D615, DARK, 0xF6D615, 0xC9B010, {}},
    {"s-berlin", "S-Bahn Berlin (483/484)", METRO, 0xE9C77B, 0xA6192E, 0xE9C77B, DARK, SMOKED, 0x8D9499, {.sill = 0xA6192E, .chin = 0xA6192E}},
    {"bvg-bus", "Bus Berlin", LONG_BUS, 0xF6D615, 0xE0BC00, DARK, DARK, SMOKED, 0xF6D615, {}},
    // Kiel, Sylt, Hamburg
    {"kvg-bus", "Bus Kiel", LONG_BUS, 0xE8EBED, 0xC9CFD3, DARK, DARK, SMOKED, 0xE8EBED, {}},
    {"svg-bus", "Bus Sylt", LONG_BUS, 0x35A8D8, 0x2A8CB8, DARK, DARK, SMOKED, 0xE8EDF0, {.trim = 0x1F4FA8}},
    {"hha-u", "U-Bahn Hamburg (DT5)", METRO, 0xC6CCD0, 0x6E767C, 0xC6CCD0, DARK, 0xD8232E, 0xB4BBC0, {.rim = 0xD8232E}},
    {"s-hamburg", "S-Bahn Hamburg (490)", METRO, 0xD8232E, 0xF2F4F5, 0xD8232E, DARK, 0xF2F4F5, 0xB4BBC0, {.rim = 0xE4E8EB, .chin = 0xE4E8EB}},
    {"hha-bus", "Bus Hamburg (Hochbahn)", LONG_BUS, 0xECEFF1, 0xD8232E, DARK, DARK, SMOKED, 0xECEFF1, {.sill = 0xD8232E}},
    {"vhh-bus", "Bus Hamburg (VHH)", LONG_BUS, 0xB9C0C5, 0x9AA2A8, DARK, DARK, SMOKED, 0xB9C0C5, {}},
    // other buses
    {"rsvg-bus", "Bus Rhein-Sieg", BUS, 0xDFE3E6, 0x12877F, DARK, DARK, SMOKED, 0xC3CACF, {.trim = 0x12877F}},
    {"rheinbahn-bus", "Bus Düsseldorf", BUS, 0xC9CED2, 0x9FA6AB, DARK, DARK, SMOKED, 0xC9CED2, {.rim = 0xE2001A, .chin = 0xE2001A}},
    {"bogestra-bus", "Bus Bochum/Dortmund", BUS, 0xE4E8EB, 0xD3202A, DARK, DARK, SMOKED, 0xE4E8EB, {.trim = 0x2E9E4B}},
    {"dvg-bus", "Bus Duisburg", BUS, 0xE4E8EB, 0xD3202A, DARK, DARK, SMOKED, 0xE4E8EB, {}},
    {"evag-bus", "Bus Erfurt", BUS, 0xE4E7E9, 0xC3C9CD, DARK, DARK, SMOKED, 0xA50F28, {.trim = 0xA50F28}},
    {"jena-bus", "Bus Jena", BUS, 0xE4E8EB, 0xCFD5D9, DARK, DARK, SMOKED, 0xE4E8EB, {.belt = 0x1F5FB0, .sill = 0xF5C400}},
    {"yellow-bus", "Bus, gelb", BUS, 0xFFD400, 0xE0B400, DARK, DARK, SMOKED, 0xFFD400, {}},
    {"red-bus", "Bus, rot", BUS, 0xD8232E, 0xA8151F, DARK, DARK, SMOKED, 0xC9CED2, {}},
    {"blue-bus", "Bus, blau", BUS, 0x2C8FDB, 0x1D6FB0, DARK, DARK, SMOKED, 0x2C8FDB, {}},
    {"white-bus", "Bus, weiß", BUS, 0xDCE1E5, 0x98A1A8, DARK, DARK, SMOKED, 0xC3CACF, {}},
    // trains
    {"db", "Nahverkehrszug, rot", TRAIN, 0xE2001A, 0xB4BBC0, DARK, DARK, 0xF2F4F5, 0x8D9499, {}},
    {"s-rhein-ruhr", "S-Bahn Rhein-Ruhr", TRAIN, 0xE4E8EB, 0xB4BBC0, DARK, DARK, 0x3FA535, 0x8D9499, {.rim = 0x3FA535, .chin = 0x3FA535}},
    {"rrx", "RRX (Desiro HC)", TRAIN, 0x77736E, 0x5C5852, DARK, DARK, 0xF07D00, 0xB4BBC0, {.rim = 0xECEFF1, .chin = 0xF07D00}},
    {"erixx", "erixx (FLIRT Akku)", TRAIN, 0x1F3F94, 0x1A347C, 0x16235A, 0x16235A, 0x35B9D3, 0x8D9499, {.belt = 0xE8EDF0, .rim = 0x35B9D3, .chin = 0x35B9D3}},
    {"white-train", "Nahverkehrszug, weiß", TRAIN, 0xDCE1E5, 0x2E6FB7, DARK, DARK, 0x2E6FB7, 0x8D9499, {}},
    {"ice", "ICE", "iowdwJowwwPJowdwoI", 0xE1E5E8, 0xB0B8BD, DARK, DARK, 0xE1E5E8, 0xB0B8BD, {.belt = 0xE2001A}},
    {"flix", "FlixTrain", "towdwwJowwPwdwJowwwoT", 0x73D700, 0x4E9A00, 0x73D700, DARK, 0x73D700, 0x4E9A00, {}},
    {"tram", "Straßenbahn", MID_TRAM, 0xDDE2E5, 0xD3202A, DARK, DARK, 0xDDE2E5, 0xB9BFC2, {}},
    {"ferry", "Fähre", "Y", 0xDDE3E8, 0x1F4E79, 0xDDE3E8, 0xDDE3E8, 0x1F4E79, 0xE2A100, {}},
    {"van", "Linientaxi", "V", 0xF3EFDF, 0xC9C3AE, DARK, DARK, 0xF3EFDF, 0xF3EFDF, {}},
};
int carCount() { return sizeof CARS / sizeof CARS[0]; }
const Car& carAt(int i) { return CARS[i >= 0 && i < carCount() ? i : 0]; }
int carIndex(const char* id) {
  for (int i = 0; i < carCount(); i++)
    if (id && !strcmp(CARS[i].id, id)) return i;
  return -1;
}

// Karlsruhe after Wikipedia (Straßenbahn/Stadtbahn Karlsruhe, December 2026): 8, 17, 18 = GT8-100C/2S, S1/S11/S12 = NET 2012. Where a line
// has several types, the most frequent one is taken; 1-6 after the enthusiasts' forum. Everybody can choose another one in the web page.
struct LineOf {
  uint8_t op;
  const char* line;
  const char* car;
};
static const LineOf LINES[] = {
    {OP_VBK, "1", "gt8n"}, {OP_VBK, "5", "gt6n"}, {OP_VBK, "6", "gt6n"}, {OP_VBK, "8", "gt8c"}, {OP_VBK, "17", "gt8c"}, {OP_VBK, "18", "gt8c"},
    {OP_VBK, "S1", "net2012"}, {OP_VBK, "S11", "net2012"}, {OP_VBK, "S12", "net2012"}, {OP_VBK, "S2", "net2012"},
    {OP_AVG, "S31", "gt8m"}, {OP_AVG, "S32", "gt8m"}, {OP_AVG, "S4", "et2010"}, {OP_AVG, "S41", "et2010"}, {OP_AVG, "S42", "et2010"},
    {OP_AVG, "S5", "et2010"}, {OP_AVG, "S51", "et2010"}, {OP_AVG, "S52", "et2010"}, {OP_AVG, "S6", "gt8m"}, {OP_AVG, "S7", "et2010"},
    {OP_AVG, "S8", "gt8m"},
    // the low-floor lines among the Stadtbahn lines of Dortmund and Düsseldorf
    {OP_DSW, "U43", "ngt8"}, {OP_DSW, "U44", "ngt8"},
    {OP_RHEINBAHN, "U71", "nf8"}, {OP_RHEINBAHN, "U72", "nf8"}, {OP_RHEINBAHN, "U73", "nf8"}, {OP_RHEINBAHN, "U83", "nf8"},
};
struct Livery {
  uint8_t op;
  Kind kind;  // OTHER = everything else of that operator
  const char* car;
};
static const Livery LIVERIES[] = {
    {OP_VBK, Kind::BUS, "vbk-bus"}, {OP_VBK, Kind::OTHER, "net2012"}, {OP_AVG, Kind::BUS, "vbk-bus"}, {OP_AVG, Kind::OTHER, "et2010"},
    {OP_DVB, Kind::BUS, "dvb-bus"}, {OP_DVB, Kind::TAXI, "van"}, {OP_DVB, Kind::FERRY, "ferry"}, {OP_DVB, Kind::OTHER, "dvb-tram"},
    {OP_CVAG, Kind::BUS, "cvag-bus"}, {OP_CVAG, Kind::OTHER, "cvag-tram"}, {OP_CBC, Kind::OTHER, "c-bahn"},
    {OP_DBFV, Kind::OTHER, "ice"}, {OP_DB, Kind::BUS, "red-bus"}, {OP_DB, Kind::FAST, "ice"}, {OP_DB, Kind::OTHER, "db"}, {OP_NX, Kind::OTHER, "rrx"},
    {OP_FLIX, Kind::OTHER, "flix"}, {OP_ERIXX, Kind::OTHER, "erixx"},
    {OP_BOGESTRA, Kind::BUS, "bogestra-bus"}, {OP_BOGESTRA, Kind::METRO, "tango"}, {OP_BOGESTRA, Kind::OTHER, "variobahn"},
    {OP_RUHRBAHN, Kind::BUS, "yellow-bus"}, {OP_RUHRBAHN, Kind::METRO, "essen-u"}, {OP_RUHRBAHN, Kind::OTHER, "nf2"},
    {OP_RHEINBAHN, Kind::BUS, "rheinbahn-bus"}, {OP_RHEINBAHN, Kind::METRO, "hf6"}, {OP_RHEINBAHN, Kind::OTHER, "nf8"},
    {OP_WSW, Kind::HANGING, "schwebebahn"}, {OP_WSW, Kind::OTHER, "blue-bus"},
    {OP_DSW, Kind::BUS, "bogestra-bus"}, {OP_DSW, Kind::OTHER, "b-wagen"},
    {OP_DVG, Kind::BUS, "dvg-bus"}, {OP_DVG, Kind::METRO, "b-wagen"}, {OP_DVG, Kind::OTHER, "dvg"},
    {OP_BVG, Kind::BUS, "bvg-bus"}, {OP_BVG, Kind::METRO, "bvg-u"}, {OP_BVG, Kind::FERRY, "ferry"}, {OP_BVG, Kind::OTHER, "flexity"},
    {OP_SBAHN_BERLIN, Kind::OTHER, "s-berlin"},
    {OP_EVAG, Kind::BUS, "evag-bus"}, {OP_EVAG, Kind::OTHER, "tramlink"}, {OP_JENA, Kind::BUS, "jena-bus"}, {OP_JENA, Kind::OTHER, "lichtbahn"},
    {OP_KVG, Kind::FERRY, "ferry"}, {OP_KVG, Kind::OTHER, "kvg-bus"}, {OP_SVG, Kind::OTHER, "svg-bus"},
    {OP_HOCHBAHN, Kind::METRO, "hha-u"}, {OP_HOCHBAHN, Kind::FERRY, "ferry"}, {OP_HOCHBAHN, Kind::SBAHN, "s-hamburg"},
    {OP_HOCHBAHN, Kind::OTHER, "hha-bus"}, {OP_VHH, Kind::OTHER, "vhh-bus"}, {OP_SBAHN_HAMBURG, Kind::OTHER, "s-hamburg"},
};
struct Usual {
  const char* provider;  // when the feed names no operator
  uint8_t op;
};
static const Usual USUAL[] = {{"kvv", OP_VBK}, {"dvb-dresden", OP_DVB}, {"cvag-chemnitz", OP_CVAG}, {"ruhrbahn", OP_RUHRBAHN}, {"bvg", OP_BVG},
                              {"evag-erfurt", OP_EVAG}, {"jnv-jena", OP_JENA}, {"kvg-kiel", OP_KVG}, {"svg-sylt", OP_SVG}, {"hvv", OP_HOCHBAHN}};

static const char* livery(uint8_t op, Kind kind) {
  if (kind == Kind::LONG_BUS) kind = Kind::BUS;
  for (const Livery& l : LIVERIES)
    if (l.op == op && (l.kind == kind || l.kind == Kind::OTHER)) return l.car;
  return nullptr;
}

uint8_t carFor(const Settings& s, const char* line, Kind kind, uint8_t op) {
  for (int i = 0; i < s.look.carCount; i++)
    if (sameLine(line, s.look.cars[i].line, strlen(s.look.cars[i].line)) && s.look.cars[i].car < carCount()) return s.look.cars[i].car;
  const char* provider = providerById(s.provider).id;
  const bool kvv = !strcmp(provider, "kvv"), vrr = !strcmp(provider, "vrr") || !strcmp(provider, "ruhrbahn");
  const bool rails = kind == Kind::TRAM || kind == Kind::SBAHN || kind == Kind::METRO || kind == Kind::OTHER;
  for (const LineOf& l : LINES) {
    const bool karlsruhe = l.op == OP_VBK || l.op == OP_AVG;  // both companies share lines, and some departures name none
    if (rails && (karlsruhe ? kvv && (op == OP_VBK || op == OP_AVG || op == OP_NONE) : l.op == op) && sameLine(line, l.line, strlen(l.line)))
      return carIndex(l.car);
  }
  // trains that look different from region to region
  if (kvv && kind == Kind::TRAIN && (op == OP_DB || op == OP_NONE)) return carIndex("bwegt");
  if (vrr && kind == Kind::SBAHN && (op == OP_DB || op == OP_NONE)) return carIndex("s-rhein-ruhr");
  const char* car = livery(op, kind);
  if (!car && !op) {
    if (!strcmp(provider, "rsvg") && kind == Kind::BUS) car = "rsvg-bus";
    else if (!strcmp(provider, "rsvg") && kind == Kind::TRAM) car = "bonn";
    else if (kind != Kind::TRAIN && kind != Kind::FAST && kind != Kind::TAXI)
      for (const Usual& u : USUAL)
        if (!strcmp(provider, u.provider)) car = livery(u.op, kind);
  }
  if (!car) switch (kind) {
    case Kind::TRAM: car = "tram"; break;
    case Kind::METRO: car = "b-wagen"; break;
    case Kind::SBAHN: car = "db"; break;
    case Kind::TRAIN: car = "white-train"; break;
    case Kind::FAST: car = "ice"; break;
    case Kind::FERRY: car = "ferry"; break;
    case Kind::TAXI: car = "van"; break;
    case Kind::HANGING: car = "schwebebahn"; break;
    default: car = "white-bus";
  }
  return std::max(carIndex(car), 0);
}

// --- pixels ---
// Ends of the vehicles, 13 rows from the roof to the wheels, nose to the right. A tail is a mirrored nose with red lights.
// R roof  B body  S skirt  F front  f reflection  g glass  h driver  L light  K underframe
// t trim  b belt  s sill  c chin  n rim, else front  m rim, else body
struct End {
  char nose, tail;
  int w;
  const char* rows[13];
};
static const End ENDS[] = {
    {')', '(', 13, {".............", "RRRRRRR......", "tttttnFFF....", "PggggnFFfF...", "PggggnFFFfF..", "PgghgnFFFFf..", "PgghgnFFFFFF.",
                    "PggggnFFFFFF.", "bbbbbnFFFFLLF", "ssssssccccccc", "SSSSSSccccccc", "KKKKKScccccc.", "............."}},
    {'}', '{', 11, {"...........", "RRRRRRR....", "ttttttmm...", "PgggmFfF...", "PgggmFFfF..", "PghgmFFFF..", "PghgmFFFFF.", "PgggmFFFFF.",
                    "bbbbccccccc", "ssssscccLLc", "SSSSSSSSSSS", "KKKKSSSSSS.", "..........."}},
    {']', '[', 10, {"..........", "RRRRRRRR..", "ttttttttt.", "PgggmFfFF.", "PgggmFFfF.", "PghgmFhFF.", "PghgmFFFFm", "BBBBmmmmmm", "bbbbbbcccc",
                    "ssssssccLL", "SSSSSSSSSS", "KKKKKKKKKS", ".........K"}},
    {'>', 'b', 8, {"........", "RRRRRR..", "ttFFFFF.", "PgnFfFF.", "PgnFFfF.", "PgnhFFF.", "PgnhFFF.", "PgnFFFFF", "bbcccccc", "ssccccLL", "SSSSSSSS",
                   "SSSSSSSS", "........"}},
    {'M', 'm', 8, {"........", "RRRRRRR.", "tmmmmmmm", "BmFFfFFm", "BmFFFfFm", "BmFhFFFm", "BmFhFFFm", "BmFFFFFm", "bmmmmmmm", "ssccccLL", "SSSSSSSS",
                   "KKKKKKKK", "........"}},
    {'T', 't', 16, {"................", "RRRRRRRRR.......", "tttttttttFF.....", "PggggBmFFfFF....", "PggggmFFFFfFF...", "PgghgmFFFFFfFF..",
                    "PgghgBmFFFFFFFF.", "BBBBBBBmmFFFFFF.", "bbbbbbbbccccFFFF", "ssssssssscccLLcc", "SSSSSSSSSSSSSSSS", "KKKKKKKKSSSSSSS.",
                    "................"}},
    {'I', 'i', 24, {"........................", "RRRRRRRRRRR.............", "BBBBBBBBBBBBBB..........", "PggggBBBBFFfFFF.........",
                    "PggggBBBBFFFfFFFF.......", "PggggBBBBFFhFFFFBBB.....", "PggggBBBBBFhFFFBBBBBB...", "BBBBBBBBBBBBBBBBBBBBBB..",
                    "bbbbbbbbbbbbbbbbbbbbbbb.", "BBBBBBBBBBBBBBBBBBBLLBBB", "SSSSSSSSSSSSSSSSSSSSSSSS", "KKKKKKKKKKKKKKSSSSSSSSS.",
                    "........................"}},
    {'s', 'S', 9, {".........", "RRRRRR...", "BBBBBFF..", "PggFFfF..", "PggFFFfF.", "PghFFFFF.", "PghFFFFFF", "PggFFFFFF", "BBBBBBFFF", "BBBBBBBLL",
                   "SSSSSSSS.", ".........", "........."}},
};
static const char* const FERRY[13] = {
    "..............EE..............................", "..............EE.....K........................", ".............EEEE....K..BBBBBBBBB.............",
    "........BBBBBBBBBBBBBBBBBBggggggBB............", "........BggBggBggBggBBBBBBgghgggfBB...........", "........BggBhgBggBghBBBBBBgghggggBB...........",
    "..BBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB....", "..B.B.B.B.B.B.B.B.B.BBBBBBBBBBB.B.B.B.B.BBB...", "KBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB.",
    "KSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSL", ".SSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSS..", "..SSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSSS...",
    "...oooooooooooooooooooooooooooooooooooooooo..."};
static const char* const VAN[13] = {
    "............YYYYYY................", "............YYYYYY................", "...RRRRRRRRRRRRRRRRRRR............", "..BBBBBBBBBBBBBBBBBBBBB...........",
    "..BggggBggggBBBBBBBBgggB..........", "..BghggBgghgBBBBBBBBghggB.........", "..BghggBgghgBBBBBBBBghgfgB........", "..BBBBBBBBBBBBBBBBBBBBBBBBBBBBB...",
    ".TBBBBBBBBBBBBBBBBBBBBBBBBBBBBBB..", ".TBBBBBBBBBBBBBBBBBBBBBBBBBBBBLL..", ".SSSSKKKSSSSSSSSSSSSSSSSKKKSSSSS..", "..SSKKMKKSSSSSSSSSSSSSSKKMKKSSS...",
    ".....KKK................KKK......."};

static uint32_t noise(uint32_t x) {
  x ^= x >> 13, x *= 0x5bd1e995u, x ^= x >> 15;
  return x * 0x9E3779B1u >> 7;
}

// 3x5 pixels per letter, rows from top to bottom, three bits each
static uint16_t glyph(char c) {
  static const uint16_t DIGITS[10] = {075557, 026227, 071747, 071717, 055711, 074717, 074757, 071122, 075757, 075717};
  static const uint16_t LETTERS[26] = {025755, 065656, 034443, 065556, 074647, 074644, 034553, 055755, 072227, 011152, 055655, 044447, 057755,
                                       065555, 025552, 065644, 025563, 065655, 034216, 072222, 055557, 055552, 055775, 055255, 055222, 071247};
  if (c >= '0' && c <= '9') return DIGITS[c - '0'];
  c &= ~0x20;
  return c >= 'A' && c <= 'Z' ? LETTERS[c - 'A'] : 0;
}

namespace {
struct Painter {
  CarImage& out;
  uint32_t seed;
  int x = 0;
  int doors[8], doorCount = 0;
  Painter(CarImage& image, uint32_t s) : out(image), seed(s) {}
  void dot(int cx, int row, uint8_t ink) {
    if (cx >= 0 && cx < CAR_W && row >= 0 && row < CAR_H) out.px[row][cx] = ink;
  }
  void fill(int cx, int row, int w, int h, uint8_t ink) {
    for (int r = row; r < row + h; r++)
      for (int c = cx; c < cx + w; c++) dot(c, r, ink);
  }
  static uint8_t ink(char c, bool tail, bool rim = false) {
    switch (c) {
      case 't': return TRIM;
      case 'b': return BELT;
      case 's': return SILL;
      case 'c': return CHIN;
      case 'n': return rim ? RIM : FRONT;
      case 'm': return rim ? RIM : BODY;
      case 'R': return ROOF;
      case 'B': return BODY;
      case 'S': return SKIRT;
      case 'P': return BAND;
      case 'F': return FRONT;
      case 'f': return tail ? FRONT : SHINE;
      case 'g': return GLASS;
      case 'h': return tail ? GLASS : HAIR;
      case 'L': return tail ? TAIL : LIGHT;
      case 'T': return TAIL;
      case 'K': return UNDER;
      case 'M': return METAL;
      case 'E': return ROOF;
      case 'Y': return SIGN_TEXT;
      case 'o': return FOAM;
      default: return CLEAR;
    }
  }
  void end(const End& e, bool tail, bool rim) {
    for (int r = 0; r < 13; r++)
      for (int c = 0; c < e.w; c++) dot(x + c, CAR_ROOF + r, ink(e.rows[r][tail ? e.w - 1 - c : c], tail, rim));
    x += e.w;
  }
  void wall(int w, uint8_t pane) {  // a piece of side wall
    const int top = CAR_ROOF + 1;
    fill(x, top, w, 1, ROOF);
    fill(x, top + 1, w, 1, TRIM);
    fill(x, top + 2, w, 5, pane);
    fill(x, top + 7, w, 1, BELT);
    fill(x, top + 8, w, 1, SILL);
    fill(x, top + 9, w, 1, SKIRT);
    fill(x, top + 10, w, 1, UNDER);
  }
  void window(int w) {
    wall(w, BAND);
    fill(x + 1, CAR_ROOF + 3, w - 1, 5, GLASS);
    const uint32_t n = noise(seed + x * 77);
    if (n % 5 < 3) {  // somebody sits there
      const int at = x + 1 + n / 8 % (w - 2);
      dot(at, CAR_ROOF + 5, HAIR), dot(at + 1, CAR_ROOF + 5, HAIR);
      dot(at, CAR_ROOF + 6, SKIN), dot(at + 1, CAR_ROOF + 6, SKIN);
      dot(at, CAR_ROOF + 7, SHIRT), dot(at + 1, CAR_ROOF + 7, SHIRT);
    }
    x += w;
  }
  void bogie() {  // below the pieces before and after this point
    for (int c : {-4, 2}) {
      fill(x + c, CAR_ROOF + 11, 3, 2, UNDER);
      dot(x + c + 1, CAR_ROOF + 11, METAL);
    }
  }
  void busWheel() {
    fill(x - 3, CAR_ROOF + 9, 6, 1, UNDER);
    fill(x - 3, CAR_ROOF + 10, 6, 2, UNDER);
    fill(x - 2, CAR_ROOF + 12, 4, 1, UNDER);
    fill(x - 1, CAR_ROOF + 10, 2, 2, METAL);
  }
  void sign(const char* line) {  // the line number, amber on black
    char text[5] = "";
    int n = 0;
    for (; *line && n < 4; line++)
      if (glyph(*line)) text[n++] = *line;
    const int w = std::max(n * 4 + 1, 5);
    wall(w + 1, SIGN);
    fill(x, CAR_ROOF + 2, w + 1, 7, SIGN);
    for (int i = 0; i < n; i++)
      for (int r = 0; r < 5; r++)
        for (int c = 0; c < 3; c++)
          if (glyph(text[i]) >> ((4 - r) * 3 + 2 - c) & 1) dot(x + 1 + i * 4 + c, CAR_ROOF + 3 + r, SIGN_TEXT);
    x += w + 1;
  }
  void pantograph() {
    fill(x - 4, 0, 9, 1, METAL);
    for (int i = 0; i < 2; i++) dot(x - 1 + i, 1, METAL), dot(x + 1 + i, 2, METAL);
    fill(x - 3, CAR_ROOF, 8, 1, METAL);
  }
  void door(int at, int open, bool boarded, Guest guest) {  // two leaves of three pixels that slide outwards
    const int top = CAR_ROOF + 2;
    if (open) {
      fill(at, top, 6, 8, INSIDE);
      fill(at, top, 6, 1, METAL);
      if (boarded)
        for (int r = 0; r < 7; r++)
          for (int c = 0; c < MAN_W; c++)
            if (const Ink k = manInk(manRow(2, r, guest)[c], guest)) dot(at + 1 + c, top + 1 + r, k);
    }
    for (int side = 0; side < 2; side++) {
      const int lx = at + side * 3 + (side ? open : -open);
      fill(lx, top, 3, 8, DOOR);
      fill(lx, top + 6, 3, 1, MARK);
      fill(lx + (side ? 0 : 1), top + 1, 2, 5, DOOR_GLASS);
      if (!open) fill(at + 3, top, 1, 8, UNDER), dot(at + 3, top + 7, DOOR);
    }
  }
};
}  // namespace

void drawCar(const Car& car, const char* line, int open, bool boarded, uint32_t seed, CarImage& out, Guest guest) {
  memset(&out, 0, sizeof out);
  Painter p(out, seed);
  const bool hanging = *car.plan == 'S';
  int panto = -1, bogies[8], wheels[4], nb = 0, nw = 0;
  for (const char* c = car.plan; *c; c++) {
    if (*c == 'Y' || *c == 'V') {
      const char* const* rows = *c == 'Y' ? FERRY : VAN;
      p.x = strlen(rows[0]);
      for (int r = 0; r < 13; r++)
        for (int i = 0; i < p.x; i++) p.dot(i, CAR_ROOF + r, Painter::ink(rows[r][i], false));
      p.doors[p.doorCount++] = *c == 'Y' ? 20 : 13;
      continue;
    }
    bool end = false;
    for (const End& e : ENDS)
      if (*c == e.nose || *c == e.tail) p.end(e, *c == e.tail, car.more.rim), end = true;
    if (end) continue;
    switch (*c) {
      case '|':
        p.wall(3, BAND);
        p.dot(p.x, CAR_ROOF + 1, CLEAR), p.dot(p.x, CAR_ROOF + 9, TAIL), p.dot(p.x, CAR_ROOF + 8, TAIL);
        p.x += 3;
        break;
      case 'w': p.window(5); break;
      case 'W': p.window(5), p.window(5); break;
      case 'D':
        p.wall(8, BAND);
        if (p.doorCount < 8) p.doors[p.doorCount++] = p.x + 1;
        p.x += 8;
        break;
      case 'd':
        p.wall(8, BODY);
        if (p.doorCount < 8) p.doors[p.doorCount++] = p.x + 1;
        p.x += 8;
        break;
      case 'J':
        p.fill(p.x, CAR_ROOF + 1, 3, 10, JOINT);
        for (int r = 1; r < 11; r++) p.dot(p.x + 1, CAR_ROOF + r, UNDER);
        p.x += 3;
        break;
      case 'r':
        p.wall(4, BODY);
        p.fill(p.x, CAR_ROOF + 2, 4, 8, PANEL);
        p.x += 4;
        break;
      case 'X': p.sign(line); break;
      case 'P': panto = p.x; break;
      case 'o': if (nb < 8) bogies[nb++] = p.x; break;
      case 'O': if (nw < 4) wheels[nw++] = p.x; break;
    }
  }
  out.w = std::min(p.x, CAR_W);
  const int middle = p.x;
  for (int i = 0; i < nb; i++) p.x = bogies[i], p.bogie();
  for (int i = 0; i < nw; i++) p.x = wheels[i], p.busWheel();
  if (panto >= 0) p.x = panto, p.pantograph();
  if (hanging) {
    p.fill(0, CAR_ROOF + 11, CAR_W, 2, CLEAR);
    for (int c = 0; c < out.w; c++)
      if (out.px[CAR_ROOF + 11 - 1][c] == UNDER) out.px[CAR_ROOF + 11 - 1][c] = CLEAR;
    for (int i = 1; i <= 4; i++) p.fill(out.w * i / 5 - 1, 2, 2, 2, METAL), p.fill(out.w * i / 5 - 2, 1, 4, 1, UNDER);
  }
  // the passenger takes the door nearest to the middle of the front half
  out.door = p.doorCount ? p.doors[0] : 0;
  for (int i = 0; i < p.doorCount; i++)
    if (std::abs(p.doors[i] - middle * 6 / 10) < std::abs(out.door - middle * 6 / 10)) out.door = p.doors[i];
  for (int i = 0; i < p.doorCount; i++) p.door(p.doors[i], open, boarded && p.doors[i] == out.door, guest);
}

void carFront(const CarImage& car, int first, uint8_t out[CAR_H]) {
  int above = 0;  // the last row with something in it
  for (int row = first; row < CAR_H; row++) {
    int end = car.w;
    while (end > 0 && !car.px[row][end - 1]) end--;
    if (end && !above) std::fill(out, out + row, end);
    if (end) above = end;
    out[row] = above;
  }
}

void drawTrack(const Car& car, uint8_t out[CAR_H][TILE_W]) {
  memset(out, 0, CAR_H * TILE_W);
  const bool bus = strchr(car.plan, 'O') || *car.plan == 'V';
  for (int c = 0; c < TILE_W; c++) {
    if (*car.plan == 'S') out[0][c] = c < 1 ? UNDER : METAL;
    else if (*car.plan == 'Y') out[CAR_H - 1][c] = c < 3 ? FOAM : WATER;
    else out[CAR_H - 1][c] = bus ? UNDER : c < 2 ? UNDER : METAL;
  }
}

const char* manRow(int frame, int row, Guest guest) { return guestRows(guest, frame)[row < 0 || row >= MAN_H ? 0 : row]; }
Ink manInk(char c, Guest guest) {
  const Ink k = c == 'h' ? HAIR : c == 's' ? SKIN : c == 'c' ? SHIRT : c == 'p' ? TROUSERS : CLEAR;
  return k && guest ? Ink(k - SKIN + GUEST_SKIN) : k;
}

uint32_t inkColor(const Car& car, uint8_t ink, uint32_t seed, bool dark, Guest guest) {
  static const uint32_t SHIRTS[] = {0x2F80ED, 0xE5484D, 0x2E9E5B, 0xA05BD6, 0xF08A24, 0x12A5A5};
  static const uint32_t HAIRS[] = {0x2B1B12, 0x6B4226, 0xC58B3A, 0x3A3F45};
  uint32_t c = 0;
  auto either = [](uint32_t special, uint32_t usual) { return special ? special : usual; };
  switch (ink) {
    case ROOF: c = car.roof; break;
    case BODY: c = car.body; break;
    case SKIRT: c = car.low; break;
    case BAND: c = car.band; break;
    case FRONT: c = car.front == DARK && dark ? 0x37424C : car.front; break;
    case SHINE: c = 0x9FB6C6; break;
    case GLASS: c = dark ? 0xFFDF8A : 0x5E7E93; break;  // lit at night
    case DOOR: c = car.door; break;
    case DOOR_GLASS: c = dark ? 0xF2CB6C : 0x48636F; break;
    case INSIDE: c = 0xFFE9A8; break;
    case UNDER: c = dark ? 0x4B545C : 0x2B3034; break;
    case METAL: c = dark ? 0x8D979F : 0x7E888F; break;
    case JOINT: c = dark ? 0x5B656D : 0x4A5259; break;
    case LIGHT: c = 0xFFF6C8; break;
    case TAIL: c = 0xE8202A; break;
    case SIGN: c = 0x15181A; break;
    case SIGN_TEXT: c = 0xFFB52E; break;
    case TRIM: c = either(car.more.trim, car.body); break;
    case BELT: c = either(car.more.belt, car.body); break;
    case SILL: c = either(car.more.sill, car.body); break;
    case RIM: c = car.more.rim; break;
    case CHIN: c = either(car.more.chin, car.body); break;
    case MARK: c = either(car.more.mark, car.door); break;
    case PANEL: c = car.more.panel; break;
    case SKIN: c = noise(seed) & 1 ? 0xF1C9A5 : 0xB07A4F; break;
    case HAIR: c = HAIRS[noise(seed + 1) % 4]; break;
    case SHIRT: c = SHIRTS[noise(seed + 2) % 6]; break;
    case TROUSERS: c = dark ? 0x7C8FA3 : 0x33475B; break;
    case WATER: c = 0x3E8FC4; break;
    case FOAM: c = 0xCFE8F5; break;
  }
  if (ink >= GUEST_SKIN) c = guestColor(guest, "shcp"[ink - GUEST_SKIN]);
  return c;
}

// --- movement ---
CarLayout carLayout(int rowH, int carW, int left, int right) {
  CarLayout l;
  l.scale = std::max((rowH - 1) / CAR_H, 1);
  l.first = 0;
  if ((rowH - 1) / (CAR_H - CAR_ROOF) > l.scale && l.scale == 1) l.scale = 2, l.first = CAR_ROOF;  // rather large without the pantograph
  while (l.scale > 1 && carW * l.scale > 320) l.scale--, l.first = 0;
  l.top = rowH - (CAR_H - l.first) * l.scale;
  const int w = carW * l.scale;
  l.stopX = right - left >= w ? (left + right - w) / 2 : (320 - w) / 2;
  return l;
}

constexpr int ARRIVE = 1800, DOORS = 360, OPENED = ARRIVE + DOORS, CLOSE = 3700, GO = CLOSE + DOORS + 200, ABOARD = 2700, GONE = SCENE_MS - 250;
constexpr int THERE = 2350;  // the passenger has reached the door

bool sceneRests(uint32_t ms) { return ms >= uint32_t(THERE) && ms < uint32_t(CLOSE); }

Scene sceneAt(uint32_t ms, const CarLayout& l, const CarImage& car) {
  const int t = ms, w = car.w * l.scale;
  Scene s = {l.stopX, 0, false, 0, -1, false};
  if (t < ARRIVE) {  // brakes evenly until it stands
    const float left = 1 - float(t) / ARRIVE;
    s.x = l.stopX - int((l.stopX + w) * left * left);
  } else if (t < OPENED) {
    s.open = 1 + (t - ARRIVE) * DOOR_STEPS / DOORS;
  } else if (t < CLOSE) {
    s.open = DOOR_STEPS;
  } else if (t < CLOSE + DOORS) {
    s.open = DOOR_STEPS - 1 - (t - CLOSE) * DOOR_STEPS / DOORS;
  } else if (t >= GO) {
    const float f = float(t - GO) / (GONE - GO);
    s.x = l.stopX + int((320 - l.stopX) * f * f);
  }
  s.open = std::min(std::max(s.open, 0), DOOR_STEPS);
  s.boarded = t >= ABOARD;
  const int doorX = l.stopX + (car.door + 1) * l.scale;
  if (t >= 500 && t < ABOARD) {  // somebody hurries to catch it
    const int from = 320;
    s.manX = t < THERE ? from - (from - doorX) * (t - 500) / (THERE - 500) : doorX;
    s.manFrame = t < THERE ? t / 110 % 2 : 2;
  }
  s.over = t >= int(SCENE_MS);
  return s;
}
