#include "effects.h"
#include "sprites.h"

CRGB leds[NUM_LEDS + 1];

static uint8_t  current   = FX_FIRE;
static uint32_t lastFrame = 0;

// Période d'image (ms) de chaque effet, même ordre que EffectId
static const uint16_t kPeriod[FX_COUNT] = { 20, 8, 200, 200, 10, 10, 10 };

/*********************************************************************************************************
 * Helpers
 */
// [0;0] en haut à gauche, câblage en serpentin par colonnes.
// Hors matrice -> pixel poubelle (évite toute écriture hors tableau).
uint16_t XY(int16_t x, int16_t y) {
  if (x < 0 || y < 0 || x >= kMatrixWidth || y >= kMatrixHeight) return NUM_LEDS;
  if ((x & 1) == 0) y = (kMatrixHeight - 1) - y;
  return x * kMatrixHeight + y;
}

// équivalent de dimVideo() de FastLED (déplacée dans un namespace selon les versions)
static inline uint8_t dimVideo(uint8_t x) { return ((uint16_t)x * x >> 8) + (x ? 1 : 0); }

template <uint32_t N> static void showSprite(const Sprite<N> &s) {
  for (uint8_t y = 0; y < s.h; y++)
    for (uint8_t x = 0; x < s.w; x++)
      leds[XY((s.x + x) % kMatrixWidth, s.y + y)] = CRGB(s.data[x + y * s.w]);
}

template <uint32_t N> static void moveSprite(Sprite<N> &s) {
  s.x += s.dx;
  s.y += s.dy;
}

/*********************************************************************************************************
 * Effets simples
 */
static void fxXyTester() {
  static uint8_t x = 0, y = 0, hue = 0;
  leds[XY(x, y)] = CHSV(hue, 255, 255);
  if (++x >= kMatrixWidth) { x = 0; y++; hue++; }
  if (y >= kMatrixHeight) { y = x = 0; FastLED.clear(); }
}

static void fxHueRotation() {
  uint32_t ms = millis();
  int32_t yHueDelta32 = ((int32_t)cos16(ms * 27) * (350 / kMatrixWidth));
  int32_t xHueDelta32 = ((int32_t)cos16(ms * 39) * (310 / kMatrixHeight));
  uint8_t lineStartHue = ms / 65536;
  int8_t yd = yHueDelta32 / 32768, xd = xHueDelta32 / 32768;
  for (uint8_t y = 0; y < kMatrixHeight; y++) {
    lineStartHue += yd;
    uint8_t pixelHue = lineStartHue;
    for (uint8_t x = 0; x < kMatrixWidth; x++) {
      pixelHue += xd;
      leds[XY(x, y)] = CHSV(pixelHue, 255, 255);
    }
  }
}

static void fxHue() {
  static uint8_t hue = 0;
  for (uint8_t x = 0; x < kMatrixWidth; x++)           // une colonne = kMatrixHeight LEDs
    fill_solid(&leds[x * kMatrixHeight], kMatrixHeight, CHSV(hue + kMatrixHeight * x, 255, 255));
  hue++;
}

/*********************************************************************************************************
 * Pac-Man
 */
static bool openMouth = true;

static void fxPacChase() {
  showSprite(pinkGhost);
  showSprite(openMouth ? pacmanOpenMouth : pacmanClosedMouth);
  openMouth = !openMouth;
  moveSprite(pacmanOpenMouth);
  moveSprite(pacmanClosedMouth);
  pinkGhost.x = pacmanOpenMouth.x + 8;
}

static void fxPacman() {
  showSprite(openMouth ? pacmanOpenMouth : pacmanClosedMouth);
  openMouth = !openMouth;

  int pos = pacmanOpenMouth.x % 16;
  const bool gumVisible[4] = {
    pos > 2 && pos < 11,
    pos > 6 && pos < 15,
    pos > 10 || pos < 3,
    pos > 14 || pos < 7,
  };
  for (uint8_t i = 0; i < 4; i++) {
    if (!gumVisible[i]) continue;
    Sprite<4> g = pacGum;
    g.x = 1 + 4 * i;
    showSprite(g);
  }
  moveSprite(pacmanOpenMouth);
  moveSprite(pacmanClosedMouth);
}

/*********************************************************************************************************
 * Feu (Stefan Petrick, FastLED Fire 2018)
 */
static CRGBPalette16 Pal = LavaColors_p;   // OceanColors_p = feu sous l'eau...
static uint8_t noiseMap[kMatrixWidth][kMatrixHeight];
static uint8_t heat[NUM_LEDS];

static void fxFire() {
  const uint8_t centreX = (kMatrixWidth / 2) - 1;
  const uint8_t centreY = (kMatrixHeight / 2) - 1;
  uint32_t ms = millis();

  uint16_t ctrl1 = inoise16(11 * ms, 0, 0);
  uint16_t ctrl2 = inoise16(13 * ms, 100000, 100000);
  uint16_t ctrl  = (ctrl1 + ctrl2) / 2;

  const uint8_t speed = 27;
  uint32_t fx = 3 * ctrl * speed;     // vent
  uint32_t fy = 15 * ms * speed;      // vitesse ascensionnelle
  uint32_t fz = 3 * ms * speed;
  uint32_t scaleX = ctrl1 / 2;
  uint32_t scaleY = ctrl2 / 2;

  for (uint8_t i = 0; i < kMatrixWidth; i++) {
    uint32_t ioffset = scaleX * (int32_t)(i - centreX);
    for (uint8_t j = 0; j < kMatrixHeight; j++) {
      uint32_t joffset = scaleY * (int32_t)(j - centreY);
      noiseMap[i][j] = (inoise16(fx + ioffset, fy + joffset, fz) + 1) >> 8;
    }
  }

  // ligne du bas = braises
  for (uint8_t x = 0; x < kMatrixWidth; x++) {
    heat[XY(x, kMatrixHeight - 1)] = noiseMap[x][0];
  }
  // la chaleur monte d'une ligne
  for (uint8_t y = 0; y < kMatrixHeight - 1; y++)
    for (uint8_t x = 0; x < kMatrixWidth; x++)
      heat[XY(x, y)] = heat[XY(x, y + 1)];
  // refroidissement piloté par le bruit (clamp : l'ancien code débordait de uint8_t)
  for (uint8_t y = 0; y < kMatrixHeight - 1; y++)
    for (uint8_t x = 0; x < kMatrixWidth; x++) {
      uint16_t d = (uint16_t)(noiseMap[x][y] / FIRE_HEIGHT);
      if (d > 255) d = 255;
      heat[XY(x, y)] = scale8(heat[XY(x, y)], 255 - d);
    }
  for (uint8_t y = 0; y < kMatrixHeight; y++)
    for (uint8_t x = 0; x < kMatrixWidth; x++)
      leds[XY(x, y)] = ColorFromPalette(Pal, heat[XY(x, y)]);
}

/*********************************************************************************************************
 * Feux d'artifice (FireworksXY, Mark Kriegsman 2013)
 */
static saccum78 gGravity = 10;
static fract8   gBounce  = 200;
static fract8   gDrag    = 255;
static bool     gSkyburst = false;
static accum88  gBurstx, gBursty;
static saccum78 gBurstxv, gBurstyv;
static CRGB     gBurstcolor;
static uint8_t  gFlash = 0;

static int16_t scale15by8_local(int16_t i, fract8 scale) {
  return (int32_t)((int32_t)i * scale) / 256;
}

static void screenscale(accum88 a, uint8_t N, uint8_t &screen, uint8_t &screenerr) {
  uint8_t ia = a >> 8;
  screen = scale8(ia, N);
  uint8_t m = screen * (256 / N);
  screenerr = (ia - m) * scale8(255, N);
}

// Pixel du modèle (avec bordure) -> matrice. Origine du modèle en bas (le sol).
static void addModel(int16_t mx, int16_t my, const CRGB &c) {
  int16_t x = mx - PIXEL_X_OFFSET;
  int16_t y = my - PIXEL_Y_OFFSET;
  if (x < 0 || x >= kMatrixWidth || y < 0 || y >= kMatrixHeight) return;
  leds[XY(x, (kMatrixHeight - 1) - y)] += c;
}

class Dot {
public:
  uint8_t show = 0;
  uint8_t theType = 0;
  accum88 x = 0, y = 0;
  saccum78 xv = 0, yv = 0;
  CRGB color = CRGB::Black;

  void Draw() {
    if (!show) return;
    uint8_t ix, xe, iy, ye;
    screenscale(x, MODEL_WIDTH, ix, xe);
    screenscale(y, MODEL_HEIGHT, iy, ye);
    uint8_t yc = 255 - ye, xc = 255 - xe;
    auto mk = [&](uint8_t a, uint8_t b) {
      return CRGB(dimVideo(scale8(scale8(color.r, a), b)),
                  dimVideo(scale8(scale8(color.g, a), b)),
                  dimVideo(scale8(scale8(color.b, a), b)));
    };
    addModel(ix,     iy,     mk(yc, xc));
    addModel(ix,     iy + 1, mk(ye, xc));
    addModel(ix + 1, iy,     mk(yc, xe));
    addModel(ix + 1, iy + 1, mk(ye, xe));
  }

  void Move() {
    if (!show) return;
    yv -= gGravity;
    xv = scale15by8_local(xv, gDrag);
    yv = scale15by8_local(yv, gDrag);

    if (theType == SPARK) {
      xv = scale15by8_local(xv, gDrag);
      yv = scale15by8_local(yv, gDrag);
      if (!color) show = 0;
    }

    // rebond au sol
    if (yv < 0 && (y < (-yv))) {
      if (theType == SPARK) {
        show = 0;
      } else {
        yv = -yv;
        yv = scale15by8_local(yv, gBounce);
        if (yv < 500) show = 0;
      }
    }

    // sommet : l'obus explose
    if (yv < -300 && theType == SHELL) {
      if (y > (uint16_t)0x8000) gFlash = 2;
      show = 0;
      gSkyburst = true;
      gBurstx = x; gBursty = y; gBurstxv = xv; gBurstyv = yv;
      gBurstcolor = color;
    }

    if (theType == SPARK) {
      if (((xv > 0) && (x > xv)) || ((xv < 0) && (x < (0xFFFF + xv)))) x += xv;
      else show = 0;
    } else {
      x += xv;
    }
    y += yv;
  }

  void GroundLaunch() {
    yv = 600 + random16(300 + (25 * kMatrixHeight));
    xv = (int16_t)random16(600) - (int16_t)300;
    y = 0;
    x = 0x8000;
    hsv2rgb_rainbow(CHSV(random8(), 240, 200), color);
    show = 1;
  }

  void Skyburst(accum88 basex, accum88 basey, saccum78 basedv, CRGB &basecolor) {
    yv = (int16_t)random16(1500) - (int16_t)500;
    xv = basedv + (int16_t)random16(2000) - (int16_t)1000;
    y = basey;
    x = basex;
    color = basecolor;
    color *= 4;
    theType = SPARK;
    show = 1;
  }
};

static Dot gDot;
static Dot gSparks[NUM_SPARKS];

static void fxFireworks() {
  random16_add_entropy(random());
  fill_solid(leds, NUM_LEDS, CRGB(0, 0, 2));
  leds[random8(NUM_LEDS)] = CRGB(2, 0, 2);

  gDot.Move();
  gDot.Draw();
  for (uint8_t b = 0; b < NUM_SPARKS; b++) {
    gSparks[b].Move();
    gSparks[b].Draw();
  }
  if (gFlash) { fill_solid(leds, NUM_LEDS, CRGB(80, 80, 80)); gFlash--; }

  static uint16_t launchcountdown = 0;
  if (gDot.show == 0) {
    if (launchcountdown == 0) {
      gDot.GroundLaunch();
      gDot.theType = SHELL;
      launchcountdown = random16(350) + 1;
    } else {
      launchcountdown--;
    }
  }

  if (gSkyburst) {
    uint8_t nsparks = random8(NUM_SPARKS / 2, NUM_SPARKS + 1);
    for (uint8_t b = 0; b < nsparks; b++)
      gSparks[b].Skyburst(gBurstx, gBursty, gBurstyv, gBurstcolor);
    gSkyburst = false;
  }
}

/*********************************************************************************************************
 * Ordonnanceur
 */
void effectSelect(uint8_t id) {
  if (id >= FX_COUNT) return;
  current = id;
  lastFrame = 0;
  FastLED.clear();
}

uint8_t effectCurrent() { return current; }

void effectsLoop() {
  uint32_t now = millis();
  if (now - lastFrame < kPeriod[current]) return;
  lastFrame = now;

  switch (current) {
    case FX_XY_TEST:      fxXyTester();    break;
    case FX_HUE_ROTATION: fxHueRotation(); break;
    case FX_PAC_CHASE:    fxPacChase();    break;
    case FX_PACMAN:       fxPacman();      break;
    case FX_HUE:          fxHue();         break;
    case FX_FIREWORKS:    fxFireworks();   break;
    case FX_FIRE:         fxFire();        break;
  }
  FastLED.show();
}
