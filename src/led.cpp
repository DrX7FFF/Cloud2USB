#ifdef LED_PIN
#include "led.h"
#include <Arduino.h>
#include <diskio.h>
#include "storage.h"
#include "modes.h"

static volatile uint32_t lastAccess;  // instant du dernier accès à la carte
static volatile bool ready;

// Lectures et écritures de secteurs (USB, FTP, synchro, test), interceptées à l'édition des liens (--wrap) :
// seul l'instant est noté, sans attente.
extern "C" DRESULT __real_ff_disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count);
extern "C" DRESULT __real_ff_disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count);
extern "C" DRESULT __wrap_ff_disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count) {
  lastAccess = millis();
  return __real_ff_disk_read(pdrv, buff, sector, count);
}
extern "C" DRESULT __wrap_ff_disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count) {
  lastAccess = millis();
  return __real_ff_disk_write(pdrv, buff, sector, count);
}

static void setLed(bool on, uint32_t c) {  // c : couleur 0xRRGGBB (APA102)
#ifdef LED_CLK  // APA102 : trame de début, LED (luminosité 4/31, bleu, vert, rouge), trame de fin
  static int64_t last = -1;
  int64_t v = on ? c : 0;
  if (v == last) return;
  last = v;
  uint8_t f[] = {0, 0, 0, 0, uint8_t(on ? 0xE4 : 0xE0), uint8_t(c), uint8_t(c >> 8), uint8_t(c >> 16), 0xFF, 0xFF, 0xFF, 0xFF};
  for (uint8_t b : f) shiftOut(LED_PIN, LED_CLK, MSBFIRST, b);
#else
  digitalWrite(LED_PIN, !on);  // allumée à l'état bas (XIAO)
#endif
}

static void task(void *) {
  pinMode(LED_PIN, OUTPUT);
#ifdef LED_CLK
  pinMode(LED_CLK, OUTPUT);
#endif
  for (;;) {
    uint32_t now = millis(), on = 0, off = 0;  // durées allumée / éteinte (ms)
    if (!ready) on = 1;
    else if (now - lastAccess < 400) on = 200, off = 200;
    else if (mode() == Mode::Sync) on = 1500, off = 500;
    else if (mode() == Mode::WiFi) on = 4500, off = 500;
    setLed(on && (!off || now % (on + off) < on), modeColor(mode()));
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

void startLed() { xTaskCreate(task, "led", 2048, nullptr, 1, nullptr); }
void ledReady() { ready = true; }
#endif
