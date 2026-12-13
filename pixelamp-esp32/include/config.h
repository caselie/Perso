#pragma once
#include <Arduino.h>
#include <FastLED.h>

// ---- Matrice ---------------------------------------------------------------
#ifndef LED_PIN
#define LED_PIN 5
#endif
#define COLOR_ORDER GRB
#define CHIPSET     WS2812

constexpr uint8_t kMatrixWidth  = 16;
constexpr uint8_t kMatrixHeight = 8;
#define NUM_LEDS (kMatrixWidth * kMatrixHeight)

// ---- Limites électriques ---------------------------------------------------
#define MAX_BRIGHTNESS 150   // plafond de luminosité (0-255) quand HA est à 100 %
#define LED_VOLTS      5
#define LED_MAX_MA     2000  // adapte à ton alimentation (128 LEDs = ~7,7 A max en blanc)

// ---- Feu : plus haut = flammes plus hautes (1.1 trop court, 3 trop haut) ---
#define FIRE_HEIGHT 1.7f

// ---- Feux d'artifice (modèle physique avec bordure d'1 pixel) --------------
#define MODEL_BORDER   1
#define MODEL_WIDTH    (MODEL_BORDER + kMatrixWidth  + MODEL_BORDER)
#define MODEL_HEIGHT   (MODEL_BORDER + kMatrixHeight + MODEL_BORDER)
#define PIXEL_X_OFFSET ((MODEL_WIDTH  - kMatrixWidth ) / 2)
#define PIXEL_Y_OFFSET ((MODEL_HEIGHT - kMatrixHeight) / 2)
#define NONE  0
#define SHELL 1
#define SPARK 2
#define NUM_SPARKS 12
