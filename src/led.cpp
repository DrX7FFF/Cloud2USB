#ifdef LED_PIN
#include "led.h"
#include <Arduino.h>
#include <diskio.h>
#include "storage.h"
#include "emb.h"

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

static void task(void *) {
  pinMode(LED_PIN, OUTPUT);
  for (;;) {
    uint32_t now = millis(), on = 0, off = 0;  // durées allumée / éteinte (ms)
    if (!ready) on = 1;
    else if (now - lastAccess < 400) on = 200, off = 200;
    else if (embState() != EmbState::Idle) on = 1000, off = 500;
    else if (mode() == Mode::Network) on = 2000, off = 500;
    digitalWrite(LED_PIN, !(on && (!off || now % (on + off) < on)));  // allumée à l'état bas (XIAO)
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

void startLed() { xTaskCreate(task, "led", 2048, nullptr, 1, nullptr); }
void ledReady() { ready = true; }
#endif
