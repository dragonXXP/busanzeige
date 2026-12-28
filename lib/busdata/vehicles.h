#pragma once
#include <cstdint>
#include "departures.h"
#include "settings.h"
#include "surprise.h"

// The little pixel vehicles that take the top departure away. Liveries drawn after photos of the real ones.
struct Car {
  const char* id;    // saved in the settings
  const char* name;
  const char* plan;  // from tail to nose, see drawCar()
  uint32_t body, low, band, front, door;  // low = skirt, band = between the windows, front = the windscreen and what is black around it
  uint32_t roof;
  struct {  // stripes and frames that only some have, 0 = nothing special there
    uint32_t trim;   // line above the windows
    uint32_t belt;   // right below the windows
    uint32_t sill;   // above the skirt
    uint32_t rim;    // frame around the windscreen
    uint32_t chin;   // below the windscreen
    uint32_t mark;   // on the doors
    uint32_t panel;  // field behind the cab
  } more;
};
int carCount();
const Car& carAt(int i);
int carIndex(const char* id);  // -1 = unknown

// What the feeds say about a departure. EFA: product name and class; HAFAS: product name only (class -1).
Kind kindOf(const char* product, int efaClass = -1);
uint8_t operatorOf(const char* code, const char* name);  // 0 = none of those with an own livery
// own choice > known vehicle of that line > livery of the operator > usual vehicle of the network
uint8_t carFor(const Settings& s, const char* line, Kind kind, uint8_t op);

// --- picture ---
constexpr int CAR_W = 128, CAR_H = 17;  // rows: 0-2 pantograph, 3-15 vehicle, 16 rail or road
constexpr int CAR_ROOF = 3;             // rows that may be left out when space is tight
constexpr int DOOR_STEPS = 3;
enum Ink : uint8_t {
  CLEAR, ROOF, BODY, SKIRT, BAND, FRONT, SHINE, GLASS, DOOR, DOOR_GLASS, INSIDE, UNDER, METAL, JOINT, LIGHT, TAIL, SIGN, SIGN_TEXT,
  TRIM, BELT, SILL, RIM, CHIN, MARK, PANEL,
  SKIN, HAIR, SHIRT, TROUSERS, WATER, FOAM, GUEST_SKIN, GUEST_HAIR, GUEST_SHIRT, GUEST_TROUSERS, INKS  // those on the seats are ordinary people
};
struct CarImage {
  int w, door;  // door = left edge of the opening the passenger takes
  uint8_t px[CAR_H][CAR_W];
};
void drawCar(const Car& car, const char* line, int open, bool boarded, uint32_t seed, CarImage& out, Guest guest = PERSON);
// The vehicle wipes its row: in every picture row, what lies left of this column has been touched. Above the vehicle its highest
// point counts, below it the lowest one. first = first picture row that is shown
void carFront(const CarImage& car, int first, uint8_t out[CAR_H]);
constexpr int TILE_W = 8;
void drawTrack(const Car& car, uint8_t out[CAR_H][TILE_W]);  // rail, road, water or the beam of a suspended railway; repeats
constexpr int MAN_W = 5, MAN_H = 8;
const char* manRow(int frame, int row, Guest guest = PERSON);  // 0, 1 = running to the left, 2 = seen from behind; ' ' = clear
Ink manInk(char c, Guest guest = PERSON);
uint32_t inkColor(const Car& car, uint8_t ink, uint32_t seed, bool dark, Guest guest = PERSON);

// --- movement ---
struct Scene {
  int x;             // left edge of the vehicle in screen pixels
  int open;          // 0..DOOR_STEPS
  bool boarded;      // the passenger is inside
  int manX, manFrame;  // manFrame -1 = not on the platform
  bool over;
};
struct CarLayout {
  int scale, top, stopX, first;  // first = first picture row that fits
};
CarLayout carLayout(int rowH, int carW, int left, int right);  // stops between badge and minutes, if it fits there
Scene sceneAt(uint32_t ms, const CarLayout& l, const CarImage& car);
constexpr uint32_t SCENE_MS = 6000;
bool sceneRests(uint32_t ms);  // it stands with open doors and nobody runs: a short wait goes unnoticed
