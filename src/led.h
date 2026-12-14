#pragma once
// LED d'état (broche LED_PIN, ou APA102 sur LED_PIN et LED_CLK, options de compilation) : allumée au démarrage, éteinte en mode USB,
// 2 s / 0,5 s en mode WiFi, 1 s / 0,5 s pendant la synchro, 0,2 s / 0,2 s pendant les accès à la carte.
#ifdef LED_PIN
void startLed();
void ledReady();  // démarrage terminé
#else
inline void startLed() {}
inline void ledReady() {}
#endif
