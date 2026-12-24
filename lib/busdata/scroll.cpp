#include "scroll.h"
#include <algorithm>

const Scroller::Item* Scroller::find(uint32_t key) const {
  for (int i = 0; i < count; i++)
    if (items[i].key == key) return &items[i];
  return nullptr;
}

int Scroller::at(uint32_t key, int width, int room) {
  Item* it = const_cast<Item*>(find(key));
  if (width <= room) {
    if (it) *it = items[--count];
    return 0;
  }
  if (!it) {
    if (count >= MAX) return 0;
    it = &items[count++];
    *it = Item{key, 0, 0, 0, !resting || !ahead, false};
  }
  it->over = width - room, it->room = room;
  return it->pos = std::min(it->pos, it->over);
}

void Scroller::keep(const uint32_t* keys, int n) {
  for (int i = count - 1; i >= 0; i--)
    if (std::find(keys, keys + n, items[i].key) == keys + n) items[i] = items[--count];
}

bool Scroller::step(uint32_t now) {
  if (!count) {
    ahead = resting = true;
    until = now + SCROLL_REST_START;
    return false;
  }
  if (resting) {
    if (int32_t(now - until) < 0) return false;
    resting = false;
    last = now;
  }
  int px = (now - last) / SCROLL_PX_MS;
  if (!px) return false;
  last += px * SCROLL_PX_MS;
  if (px > 2) px = 2, last = now;  // was held up: go on from here instead of jumping
  bool any = false, done = true;
  for (int i = 0; i < count; i++) {
    Item& it = items[i];
    const int goal = !ahead ? 0 : it.late ? it.pos : it.over;
    const int next = ahead ? std::min(it.pos + px, goal) : std::max(it.pos - px, goal);
    it.moved = next != it.pos;
    it.pos = next;
    any |= it.moved;
    done &= next == goal;
  }
  if (done) {
    ahead = !ahead, resting = true;
    until = now + (ahead ? SCROLL_REST_START : SCROLL_REST_END);
    for (int i = 0; ahead && i < count; i++) items[i].late = false;
  }
  return any;
}
