/*********************************************************************************************************
 * PixelAmp - lampe matricielle 16x8 WS2812 pilotée par Home Assistant (MQTT discovery)
 * Entités créées automatiquement dans HA :
 *   - light.pixelamp         : on/off + luminosité
 *   - select.pixelamp_effet  : choix de l'animation
 * Crédits : Firepit = FastLED Fire 2018 (Stefan Petrick), Fireworks = FireworksXY (Mark Kriegsman)
 */
#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <ArduinoHA.h>

#include "config.h"
#include "effects.h"
#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Copie include/secrets.example.h vers include/secrets.h et renseigne tes valeurs."
#endif

static Preferences prefs;
static bool    gOn  = true;
static uint8_t gBri = 128;      // 0-255 côté HA
static uint8_t gFx  = FX_FIRE;

static WiFiClient wifiClient;
static HADevice   device;
static HAMqtt     mqtt(wifiClient, device);
static HALight    light("pixelamp_light", HALight::BrightnessFeature);
static HASelect   effectSelectEntity("pixelamp_effect");

static void applyBrightness() {
  FastLED.setBrightness(scale8(gBri, MAX_BRIGHTNESS));
}

static void save() {
  prefs.putBool("on", gOn);
  prefs.putUChar("bri", gBri);
  prefs.putUChar("fx", gFx);
}

static void onLightState(bool state, HALight *l) {
  gOn = state;
  l->setState(state);
  if (!gOn) { FastLED.clear(true); }
  save();
}

static void onLightBrightness(uint8_t b, HALight *l) {
  gBri = b;
  applyBrightness();
  l->setBrightness(b);
  save();
}

static void onEffect(int8_t index, HASelect *s) {
  if (index < 0 || index >= FX_COUNT) return;
  gFx = index;
  effectSelect(gFx);
  s->setState(index);
  save();
}

static void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  WiFi.setSleep(false);   // pas d'économie d'énergie Wi-Fi : évite les coupures MQTT
#ifdef LOW_TX_POWER
  // À activer (-DLOW_TX_POWER) seulement si ta carte décroche à pleine puissance
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
#endif
  // La lampe fonctionne même sans réseau : on n'attend que 15 s
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) delay(100);
  Serial.println(WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : "Wi-Fi KO (mode hors ligne)");
}

void setup() {
  Serial.begin(115200);
  // USB natif : on laisse 2 s au moniteur série pour se connecter
  for (uint32_t t = millis(); !Serial && millis() - t < 2000;) delay(10);

  FastLED.addLeds<CHIPSET, LED_PIN, COLOR_ORDER>(leds, NUM_LEDS).setCorrection(Halogen);
  FastLED.setMaxPowerInVoltsAndMilliamps(LED_VOLTS, LED_MAX_MA);
  FastLED.setDither(DISABLE_DITHER);

  prefs.begin("pixelamp", false);
  gOn  = prefs.getBool("on", true);
  gBri = prefs.getUChar("bri", 128);
  gFx  = prefs.getUChar("fx", FX_FIRE);
  if (gFx >= FX_COUNT) gFx = FX_FIRE;
  applyBrightness();
  effectSelect(gFx);

  connectWifi();

  uint8_t mac[6];
  WiFi.macAddress(mac);
  device.setUniqueId(mac, sizeof(mac));
  device.setName("PixelAmp");
  device.setManufacturer("DIY");
  device.setModel("Matrice 16x8 ESP32");
  device.setSoftwareVersion("1.0.0");

  light.setName("Lumière");
  light.setCurrentState(gOn);
  light.setCurrentBrightness(gBri);
  light.onStateCommand(onLightState);
  light.onBrightnessCommand(onLightBrightness);

  effectSelectEntity.setName("Effet");
  effectSelectEntity.setIcon("mdi:led-strip-variant");
  effectSelectEntity.setOptions(EFFECT_OPTIONS);
  effectSelectEntity.setCurrentState(gFx);
  effectSelectEntity.onCommand(onEffect);

  if (strlen(MQTT_USER) > 0) mqtt.begin(MQTT_HOST, MQTT_PORT, MQTT_USER, MQTT_PASSWORD);
  else                       mqtt.begin(MQTT_HOST, MQTT_PORT);

  ArduinoOTA.setHostname("pixelamp");
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.begin();
}

void loop() {
  ArduinoOTA.handle();
  mqtt.loop();
  if (gOn) effectsLoop();

  // Diagnostic toutes les 5 s (visible avec `pio device monitor`)
  static uint32_t lastLog = 0;
  if (millis() - lastLog > 5000) {
    lastLog = millis();
    Serial.printf("[pixelamp] wifi=%s rssi=%ddBm ip=%s mqtt=%s on=%d fx=%d bri=%d\n",
                  WiFi.status() == WL_CONNECTED ? "OK" : "KO",
                  WiFi.RSSI(),
                  WiFi.localIP().toString().c_str(),
                  mqtt.isConnected() ? "OK" : "KO", gOn, gFx, gBri);
  }
}
