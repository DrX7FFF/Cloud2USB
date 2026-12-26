#pragma once
// Pilote d'écran : sans effet sur PC (seule l'image en mémoire compte)
#define INITR_MINI160x80_PLUGIN 6
struct Adafruit_ST7735 {
  Adafruit_ST7735(int, int, int) {}
  void initR(int) {}
  void setRotation(int) {}
  void drawRGBBitmap(int, int, uint16_t *, int, int) {}
};
