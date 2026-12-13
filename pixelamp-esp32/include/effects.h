#pragma once
#include "config.h"

extern CRGB leds[];  // NUM_LEDS + 1 (le dernier est le pixel "poubelle")

enum EffectId : uint8_t {
  FX_XY_TEST, FX_HUE_ROTATION, FX_PAC_CHASE, FX_PACMAN,
  FX_HUE, FX_FIREWORKS, FX_FIRE, FX_COUNT
};

// Liste pour Home Assistant, même ordre que EffectId
#define EFFECT_OPTIONS \
  "Test XY;Arc-en-ciel;Pac-Man poursuite;Pac-Man;Degrade;Feux d'artifice;Feu"

uint16_t XY(int16_t x, int16_t y);   // renvoie NUM_LEDS si hors matrice
void effectSelect(uint8_t id);        // change d'effet (efface la matrice)
uint8_t effectCurrent();
void effectsLoop();                   // non bloquant : dessine + show() si une image est due
