#pragma once
#include <cstdint>

// Texts that are too long for their place glide back and forth, all of them together: rest, to the end, rest, back.
constexpr int SCROLL_PX_MS = 28;  // per pixel
constexpr uint32_t SCROLL_REST_START = 2500, SCROLL_REST_END = 1500;

class Scroller {
 public:
  struct Item {
    uint32_t key;
    int pos, over;  // shifted by pos of over pixels
    int room;
    bool late;      // came along while the others were already on their way: waits for the next turn
    bool moved;     // by the last step
  };
  int at(uint32_t key, int width, int room);  // how far this text is shifted now; to be called whenever it is painted
  const Item* find(uint32_t key) const;       // only texts that are too long
  void keep(const uint32_t* keys, int n);     // forgets all others
  void clear() { count = 0; }
  bool step(uint32_t now);  // true = something moved

 private:
  static constexpr int MAX = 18;  // two boards and their titles
  Item items[MAX];
  int count = 0;
  bool ahead = true, resting = true;
  uint32_t until = 0, last = 0;
};
