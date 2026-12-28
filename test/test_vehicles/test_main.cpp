#include <unity.h>
#include <cstring>
#include "providers.h"
#include "vehicles.h"

void setUp() {}
void tearDown() {}

static Settings s;
static CarImage img, open;

static const char* carOf(const char* provider, const char* line, Kind kind, const char* op = "") {
  s = Settings{};
  strcpy(s.provider, provider);
  return carAt(carFor(s, line, kind, operatorOf(op, op))).id;
}

void test_catalogue() {  // every vehicle can be saved, fits its picture and has a door for the passenger
  for (int i = 0; i < carCount(); i++) {
    const Car& c = carAt(i);
    TEST_ASSERT_EQUAL_MESSAGE(i, carIndex(c.id), c.id);  // also: no id twice
    TEST_ASSERT_TRUE_MESSAGE(strlen(c.id) < 16, c.id);
    drawCar(c, "88888888888", 0, false, 1, img);  // the widest line number
    TEST_ASSERT_TRUE_MESSAGE(img.w > 20 && img.w < CAR_W, c.id);
    drawCar(c, "S2", 0, false, 1, img);
    drawCar(c, "S2", DOOR_STEPS, false, 1, open);
    int inside = 0;
    for (int r = 0; r < CAR_H; r++) {
      for (int x = 0; x < CAR_W; x++) {
        TEST_ASSERT_TRUE(img.px[r][x] < INKS && open.px[r][x] < INKS);
        TEST_ASSERT_TRUE_MESSAGE(x < img.w || img.px[r][x] == CLEAR, c.id);
        TEST_ASSERT_TRUE_MESSAGE(img.px[r][x] != INSIDE, c.id);
        inside += open.px[r][x] == INSIDE && x >= open.door && x < open.door + 6;
      }
    }
    TEST_ASSERT_TRUE_MESSAGE(inside >= 20, c.id);
    int special[INKS] = {};  // whatever is drawn has a colour, whatever has a colour is drawn
    for (int r = 0; r < CAR_H; r++)
      for (int x = 0; x < CAR_W; x++) special[img.px[r][x]]++;
    TEST_ASSERT_TRUE_MESSAGE(!special[RIM] == !c.more.rim, c.id);
    TEST_ASSERT_TRUE_MESSAGE(!special[PANEL] == !c.more.panel, c.id);
    if (strchr("YV", *c.plan)) continue;
    TEST_ASSERT_TRUE_MESSAGE(special[TRIM] && special[BELT] && special[SILL], c.id);
    TEST_ASSERT_EQUAL_HEX32_MESSAGE(c.more.trim ? c.more.trim : c.body, inkColor(c, TRIM, 1, false), c.id);
    TEST_ASSERT_EQUAL_HEX32_MESSAGE(c.more.chin ? c.more.chin : c.body, inkColor(c, CHIN, 1, false), c.id);
    TEST_ASSERT_EQUAL_HEX32_MESSAGE(c.more.mark ? c.more.mark : c.door, inkColor(c, MARK, 1, false), c.id);
  }
  TEST_ASSERT_EQUAL(-1, carIndex("gibt es nicht"));
  TEST_ASSERT_EQUAL(-1, carIndex(nullptr));
}
void test_passenger() {
  drawCar(carAt(carIndex("gt8n")), "1", DOOR_STEPS, false, 1, img);
  drawCar(carAt(carIndex("gt8n")), "1", DOOR_STEPS, true, 1, open);
  int shirt = 0;
  for (int r = 0; r < CAR_H; r++)
    for (int x = img.door; x < img.door + 6; x++) shirt += (open.px[r][x] == SHIRT) - (img.px[r][x] == SHIRT);
  TEST_ASSERT_TRUE(shirt > 5);
}
void test_kind() {
  TEST_ASSERT_TRUE(Kind::METRO == kindOf("U       "));  // Berlin fills up with spaces
  TEST_ASSERT_TRUE(Kind::SBAHN == kindOf("S"));
  TEST_ASSERT_TRUE(Kind::BUS == kindOf("Bus"));
  TEST_ASSERT_TRUE(Kind::TRAM == kindOf("Tram"));
  TEST_ASSERT_TRUE(Kind::FERRY == kindOf("F"));
  TEST_ASSERT_TRUE(Kind::FAST == kindOf("ICE"));
  TEST_ASSERT_TRUE(Kind::TRAM == kindOf("Straßenbahn", 4));
  TEST_ASSERT_TRUE(Kind::HANGING == kindOf("Schwebebahn", 11));
  TEST_ASSERT_TRUE(Kind::LONG_BUS == kindOf("Gelenkbus", 5));
  TEST_ASSERT_TRUE(Kind::TAXI == kindOf("Linientaxi", 5));
  TEST_ASSERT_TRUE(Kind::BUS == kindOf("Schienenersatzverkehr", 17));
  TEST_ASSERT_TRUE(Kind::BUS == kindOf("", 5));
  TEST_ASSERT_TRUE(Kind::TRAIN == kindOf("", 0));
  TEST_ASSERT_TRUE(Kind::BUS == kindOf("Niederflur"));  // Hamburg
  TEST_ASSERT_TRUE(Kind::FERRY == kindOf("Katamaran"));
  TEST_ASSERT_TRUE(Kind::OTHER == kindOf(""));
  TEST_ASSERT_TRUE(Kind::OTHER == kindOf(nullptr));
}
void test_karlsruhe() {
  TEST_ASSERT_EQUAL_STRING("net2012", carOf("kvv", "S2", Kind::TRAM, "VBK"));
  TEST_ASSERT_EQUAL_STRING("net2012", carOf("kvv", "3", Kind::TRAM, "VBK"));
  TEST_ASSERT_EQUAL_STRING("gt8c", carOf("kvv", "17", Kind::TRAM, "VBK"));
  TEST_ASSERT_EQUAL_STRING("gt6n", carOf("kvv", "5", Kind::TRAM));
  TEST_ASSERT_EQUAL_STRING("et2010", carOf("kvv", "S 4", Kind::TRAM, "AVG"));
  TEST_ASSERT_EQUAL_STRING("vbk-bus", carOf("kvv", "S2", Kind::BUS, "VBK"));  // rail replacement
  TEST_ASSERT_EQUAL_STRING("et2010", carOf("kvv", "S7", Kind::TRAM, "AVG"));  // since December 2026 also to Baden-Baden, formerly S71
  TEST_ASSERT_EQUAL_STRING("gt8m", carOf("kvv", "S8", Kind::TRAM, "AVG"));
  TEST_ASSERT_EQUAL_STRING("bwegt", carOf("kvv", "RE73", Kind::TRAIN));
  TEST_ASSERT_EQUAL_STRING("bwegt", carOf("kvv", "RE7", Kind::TRAIN, "DB Regio AG"));
  TEST_ASSERT_EQUAL_STRING("ice", carOf("kvv", "72", Kind::FAST, "DBFV"));
}
void test_rhine_ruhr() {
  TEST_ASSERT_EQUAL_STRING("tango", carOf("vrr", "U35", Kind::METRO, "BGSU"));
  TEST_ASSERT_EQUAL_STRING("variobahn", carOf("vrr", "302", Kind::TRAM, "BGST"));
  TEST_ASSERT_EQUAL_STRING("b-wagen", carOf("vrr", "U47", Kind::METRO, "DSW"));
  TEST_ASSERT_EQUAL_STRING("ngt8", carOf("vrr", "U43", Kind::METRO, "DSW"));
  TEST_ASSERT_EQUAL_STRING("bogestra-bus", carOf("vrr", "U43", Kind::BUS, "DSW"));  // rail replacement
  TEST_ASSERT_EQUAL_STRING("hf6", carOf("vrr", "U79", Kind::METRO, "RBG"));
  TEST_ASSERT_EQUAL_STRING("nf8", carOf("vrr", "U71", Kind::METRO, "RBG"));
  TEST_ASSERT_EQUAL_STRING("nf8", carOf("vrr", "706", Kind::TRAM, "RBG"));
  TEST_ASSERT_EQUAL_STRING("rheinbahn-bus", carOf("vrr", "835", Kind::BUS, "RBG"));
  TEST_ASSERT_EQUAL_STRING("b-wagen", carOf("vrr", "U79", Kind::METRO, "DVG"));
  TEST_ASSERT_EQUAL_STRING("dvg", carOf("vrr", "901", Kind::TRAM, "DVG"));
  TEST_ASSERT_EQUAL_STRING("essen-u", carOf("ruhrbahn", "U11", Kind::METRO));
  TEST_ASSERT_EQUAL_STRING("nf2", carOf("vrr", "107", Kind::TRAM, "EV-T"));
  TEST_ASSERT_EQUAL_STRING("s-rhein-ruhr", carOf("vrr", "S1", Kind::SBAHN, "DBNW"));
  TEST_ASSERT_EQUAL_STRING("db", carOf("rsvg", "S12", Kind::SBAHN, "DB"));  // Cologne's are red
  TEST_ASSERT_EQUAL_STRING("bonn", carOf("rsvg", "66", Kind::TRAM));
  TEST_ASSERT_EQUAL_STRING("rrx", carOf("vrr", "RE1", Kind::TRAIN, "NX"));
}
void test_other_networks() {
  TEST_ASSERT_EQUAL_STRING("schwebebahn", carOf("vrr", "60", Kind::HANGING, "WSW"));
  TEST_ASSERT_EQUAL_STRING("bvg-u", carOf("bvg", "U2", Kind::METRO, "Berliner Verkehrsbetriebe"));
  TEST_ASSERT_EQUAL_STRING("s-berlin", carOf("bvg", "S7", Kind::SBAHN, "S-Bahn Berlin GmbH"));
  TEST_ASSERT_EQUAL_STRING("bvg-bus", carOf("bvg", "200", Kind::BUS));
  TEST_ASSERT_EQUAL_STRING("dvb-tram", carOf("dvb-dresden", "3", Kind::TRAM));
  TEST_ASSERT_EQUAL_STRING("ferry", carOf("kvg-kiel", "F1", Kind::FERRY));
  TEST_ASSERT_EQUAL_STRING("svg-bus", carOf("svg-sylt", "1", Kind::BUS));
  TEST_ASSERT_EQUAL_STRING("db", carOf("svg-sylt", "RE6", Kind::TRAIN, "DB Regio AG"));
  TEST_ASSERT_EQUAL_STRING("ice", carOf("vrr", "1124", Kind::FAST, "DB Fernverkehr AG"));
  TEST_ASSERT_EQUAL_STRING("hha-u", carOf("hvv", "U3", Kind::METRO, "Hamburger Hochbahn AG"));
  TEST_ASSERT_EQUAL_STRING("hha-bus", carOf("hvv", "5", Kind::BUS, "Hamburger Hochbahn AG"));
  TEST_ASSERT_EQUAL_STRING("vhh-bus", carOf("hvv", "1", Kind::BUS, "Verkehrsbetriebe Hamburg-Holstein GmbH"));
  TEST_ASSERT_EQUAL_STRING("s-hamburg", carOf("hvv", "S1", Kind::SBAHN, "S-Bahn Hamburg"));
  TEST_ASSERT_EQUAL_STRING("ferry", carOf("hvv", "62", Kind::FERRY, "HADAG Seetouristik und Fährdienst AG"));
  TEST_ASSERT_EQUAL_STRING("db", carOf("hvv", "RE7", Kind::TRAIN, "DB Regio AG Nord"));
  for (int i = 0; i < providerCount(); i++)  // always something, whatever the feed says
    for (int k = 0; k <= int(Kind::HANGING); k++) TEST_ASSERT_TRUE(*carOf(providerAt(i).id, "1", Kind(k)));
}
void test_own_choice() {
  s = Settings{};
  strcpy(s.provider, "kvv");
  s.look.carCount = 2;
  s.look.cars[0] = LineCar{"S 2", uint8_t(carIndex("gt8n"))};
  s.look.cars[1] = LineCar{"3", 250};  // broken
  TEST_ASSERT_EQUAL_STRING("gt8n", carAt(carFor(s, "S2", Kind::TRAM, 0)).id);
  TEST_ASSERT_EQUAL_STRING("net2012", carAt(carFor(s, "3", Kind::TRAM, 0)).id);
}
void test_layout() {  // whatever the row height: the vehicle stays inside its row and on the screen
  for (int i = 0; i < carCount(); i++) {
    drawCar(carAt(i), "S2", 0, false, 1, img);
    for (int h = 20; h <= 120; h++) {
      const CarLayout l = carLayout(h, img.w, 60, 280);
      TEST_ASSERT_TRUE(l.top >= 0 && l.top + (CAR_H - l.first) * l.scale == h);
      TEST_ASSERT_TRUE(l.stopX >= 0 && l.stopX + img.w * l.scale <= 320);
    }
  }
  const CarLayout l = carLayout(36, 106, 50, 290);  // five rows: twice the size, between badge and minutes
  TEST_ASSERT_EQUAL(2, l.scale);
  TEST_ASSERT_TRUE(l.stopX >= 50 && l.stopX + 212 <= 290);
}
void test_front() {  // the vehicle wipes exactly what it touches
  static CarImage img;
  for (int i = 0; i < carCount(); i++)
    for (int first : {0, CAR_ROOF}) {
      drawCar(carAt(i), "S2", 0, false, 1, img);
      uint8_t front[CAR_H];
      carFront(img, first, front);
      int top = -1, last = -1;
      for (int row = first; row < CAR_H; row++) {
        int end = 0;
        for (int c = 0; c < img.w; c++)
          if (img.px[row][c]) end = c + 1;
        if (end) TEST_ASSERT_EQUAL_MESSAGE(end, front[row], carAt(i).id);
        else if (top >= 0) TEST_ASSERT_EQUAL_MESSAGE(front[last], front[row], carAt(i).id);
        if (end) last = row, top = top < 0 ? row : top;
      }
      TEST_ASSERT_TRUE_MESSAGE(top >= 0, carAt(i).id);
      for (int row = first; row < top; row++) TEST_ASSERT_EQUAL_MESSAGE(front[top], front[row], carAt(i).id);  // above: the highest point
    }
}
void test_scene() {
  drawCar(carAt(0), "S2", 0, false, 1, img);
  const CarLayout l = carLayout(36, img.w, 50, 290);
  const Scene first = sceneAt(0, l, img), last = sceneAt(SCENE_MS, l, img);
  TEST_ASSERT_TRUE(first.x <= -img.w * l.scale + 1);  // starts and ends out of sight
  TEST_ASSERT_TRUE(last.x >= 320 && last.over);
  int x = first.x, most = 0;
  bool boarded = false;
  for (uint32_t t = 0; t <= SCENE_MS; t += 10) {
    const Scene c = sceneAt(t, l, img);
    TEST_ASSERT_TRUE(c.x >= x);                       // never backwards
    TEST_ASSERT_TRUE(!c.open || c.x == l.stopX);      // doors only while it stands
    TEST_ASSERT_TRUE(c.x <= l.stopX || (!c.open && c.boarded));
    TEST_ASSERT_TRUE(!sceneRests(t) || (c.x == l.stopX && c.manFrame != 0 && c.manFrame != 1 && c.open == DOOR_STEPS));
    TEST_ASSERT_TRUE(!boarded || c.boarded);
    TEST_ASSERT_TRUE(!c.boarded || boarded || c.open == DOOR_STEPS);  // gets in through an open door
    x = c.x, boarded = c.boarded, most = most > c.open ? most : c.open;
  }
  TEST_ASSERT_EQUAL(DOOR_STEPS, most);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_catalogue);
  RUN_TEST(test_passenger);
  RUN_TEST(test_kind);
  RUN_TEST(test_karlsruhe);
  RUN_TEST(test_rhine_ruhr);
  RUN_TEST(test_other_networks);
  RUN_TEST(test_own_choice);
  RUN_TEST(test_layout);
  RUN_TEST(test_front);
  RUN_TEST(test_scene);
  return UNITY_END();
}
