#pragma once
// Écran 160×80 (broches LCD_PINS) et bouton (BTN_PIN), options de compilation (T-Dongle).
// Appui court : écran suivant (Logo, Info, Synchro, WiFi), retour au logo après 20 s sans appui.
// Appui de 3 s sur Synchro : mode Synchro (synchro puis retour en mode USB), synthèse ;
// sur WiFi : mode WiFi jusqu'à un nouvel appui de 3 s (ou retour automatique en mode USB).
// L'écran suit le mode, quel que soit le déclencheur.
#ifdef LCD_PINS
#include <stdint.h>
void startScreen();
void handleScreen();            // à appeler dans loop()
void screenOrientation();       // applique settings.flip
const uint16_t *screenImage();  // image affichée, 160×80, RGB565
#else
inline void startScreen() {}
inline void handleScreen() {}
#endif
