# PixelAmp ESP32 — lampe matricielle 16×8 pilotée par Home Assistant

Portage du sketch Arduino Mega (`pixelamp.ino`) vers ESP32 (C3 Super Mini ou S3),
avec pilotage par **MQTT + découverte automatique Home Assistant**. Plus de potards :
HA gère on/off, luminosité et animation.

Entités créées dans HA : `light.pixelamp` (on/off + luminosité) et
`select.pixelamp_effet` (animation).

Effets : Test XY, Arc-en-ciel, Pac-Man poursuite, Pac-Man, Dégradé, Feux d'artifice, Feu.
L'état (on/off, luminosité, effet) est mémorisé et restauré après coupure.

## Mise en route

1. Dans HA : intégration **MQTT** + add-on **Mosquitto broker** (si pas déjà fait), et un utilisateur MQTT.
2. `cp include/secrets.example.h include/secrets.h` puis renseigne Wi-Fi / MQTT.
3. Flash (PlatformIO) :
   ```bash
   pio run -e c3_supermini -t upload   # ESP32-C3 Super Mini (données LED sur GPIO5)
   pio run -e s3 -t upload             # ESP32-S3 DevKitC   (données LED sur GPIO16)
   ```
   Super Mini : maintenir **BOOT**, brancher l'USB, relâcher. Ensuite, mises à jour possibles par Wi-Fi (OTA, hostname `pixelamp`).
4. L'appareil « PixelAmp » apparaît tout seul dans HA (Paramètres → Appareils → MQTT).

Changer de GPIO : `-DLED_PIN=…` dans `platformio.ini`. Évite 2, 8, 9 (strapping/BOOT) sur le C3.

## Câblage

```
Alim 5 V ──┬──────────────► 5 V matrice
           ├─ 1000 µF // GND (près de la matrice)
           └─► 5 V (VIN) ESP32     (ou alimenter l'ESP32 par USB)
GND commun alim ── ESP32 ── matrice
GPIO LED ─► 74AHCT125 (3,3 V→5 V) ─► [330 Ω] ─► DIN matrice
```

Ne JAMAIS alimenter 128 LEDs par le 5 V de la carte. Règle `LED_MAX_MA` (`include/config.h`)
selon ton alim : FastLED réduit la luminosité pour ne pas la dépasser.

## Ce qui a changé par rapport au sketch Mega

- `XY()` protégé : plus d'écriture hors tableau (corrompait la mémoire dans les feux d'artifice).
- Feu : le calcul de refroidissement débordait de `uint8_t` (scintillements) ; `FIRE_HEIGHT` est désormais clampé (défaut 1.7).
- Plus aucun `delay()` : tout est cadencé par `millis()`, le MQTT reste réactif.
- Éteindre = matrice effacée (avant, `nothing()` laissait la dernière image allumée).
- Sprites inutilisés supprimés (3 fantômes, R2D2, testSprite) ; flash d'explosion non bloquant.
- Wi-Fi : sur C3 Super Mini, puissance d'émission réduite (`-DLOW_TX_POWER`, nécessaire sur beaucoup de clones qui n'accrochent pas le Wi-Fi à pleine puissance) et économie d'énergie Wi-Fi désactivée (évite les coupures MQTT).

## Réglages utiles

| Fichier | Constante | Rôle |
|---|---|---|
| `include/config.h` | `MAX_BRIGHTNESS` | plafond de luminosité quand HA = 100 % |
| `include/config.h` | `LED_MAX_MA` | limite de courant |
| `include/config.h` | `FIRE_HEIGHT` | hauteur des flammes |
| `src/effects.cpp` | `Pal` | palette du feu (`OceanColors_p` = feu bleu) |
| `src/effects.cpp` | `kPeriod[]` | vitesse de chaque animation (ms/image) |
