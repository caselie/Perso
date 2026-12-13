#pragma once
#include <FastLED.h>

template <uint32_t N> struct Sprite {
  uint8_t w, h;
  uint8_t x, y;
  int8_t dx, dy;
  uint32_t data[N];
};

#define G CRGB::Gold
inline Sprite<72> pacmanOpenMouth = {
  9, 8, 8, 0, 1, 0,
  {
    0, 0, 0, G, G, G, G, 0, 0,
    0, 0, G, G, G, G, G, G, 0,
    0, G, G, CRGB::Blue, G, G, G, 0, 0,
    0, G, G, G, G, G, 0, 0, 0,
    0, G, G, G, G, G, 0, 0, 0,
    0, G, G, G, G, G, G, 0, 0,
    0, G, G, G, G, G, G, G, 0,
    0, 0, 0, G, G, G, G, 0, 0,
  }
};

inline Sprite<72> pacmanClosedMouth = {
  9, 8, 8, 0, 1, 0,
  {
    0, 0, 0, G, G, G, G, 0, 0,
    0, 0, G, G, G, G, G, G, 0,
    0, G, G, CRGB::Blue, G, G, G, G, 0,
    0, G, G, G, G, G, G, G, 0,
    0, G, G, G, G, G, G, 0, 0,
    0, G, G, G, G, G, G, G, 0,
    0, 0, G, G, G, G, G, G, 0,
    0, 0, 0, G, G, G, G, 0, 0,
  }
};
#undef G

#define P CRGB::HotPink
#define W CRGB::White
inline Sprite<72> pinkGhost = {
  9, 8, 0, 0, 1, 0,
  {
    0, 0, 0, P, P, P, 0, 0, 0,
    0, 0, P, P, P, P, P, 0, 0,
    0, P, W, W, P, W, W, P, 0,
    0, P, CRGB::Blue, W, P, CRGB::Blue, W, P, 0,
    0, P, P, P, P, P, P, P, 0,
    0, P, P, P, P, P, P, P, 0,
    0, P, P, P, P, P, P, P, 0,
    0, P, 0, P, 0, P, 0, P, 0
  }
};
#undef P
#undef W

inline Sprite<4> pacGum = {
  2, 2, 0, 3, 0, 0,
  { CRGB::White, CRGB::White, CRGB::White, CRGB::White }
};
