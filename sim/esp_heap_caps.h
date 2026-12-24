#pragma once
#include <cstddef>
// the PC has memory to spare
enum { MALLOC_CAP_8BIT };
inline size_t heap_caps_get_free_size(int) { return 0; }
inline size_t heap_caps_get_minimum_free_size(int) { return 0; }
inline size_t heap_caps_get_largest_free_block(int) { return 0; }
