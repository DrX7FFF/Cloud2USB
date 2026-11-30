#ifdef USB_TRACE
#include "usbtrace.h"
#include <WiFi.h>

// Commandes USB envoyées brutes, en TCP (port 2323), au premier client ; relevées dès le démarrage, puis pendant sa connexion.
struct Rec { uint32_t ms, lba, size; int32_t result; uint8_t cmd[16]; };  // cmd[0] = 0xFF : <size> commandes perdues
static QueueHandle_t queue = xQueueCreate(1024, sizeof(Rec));
static volatile bool on = true;
static uint32_t lost;

static void add(Rec r) {
  if (!on) return;
  r.ms = millis();
  if (lost) {
    Rec l{r.ms, 0, lost, 0, {0xFF}};
    if (xQueueSend(queue, &l, 0) != pdTRUE) { lost++; return; }
    lost = 0;
  }
  if (xQueueSend(queue, &r, 0) != pdTRUE) lost++;
}

// Lectures et écritures (interceptées à l'édition des liens, --wrap), puis toutes les autres commandes une fois traitées.
extern "C" {
int32_t __real_tud_msc_read10_cb(uint8_t lun, uint32_t lba, uint32_t offset, void *buffer, uint32_t bufsize);
int32_t __real_tud_msc_write10_cb(uint8_t lun, uint32_t lba, uint32_t offset, uint8_t *buffer, uint32_t bufsize);
int32_t __wrap_tud_msc_read10_cb(uint8_t lun, uint32_t lba, uint32_t offset, void *buffer, uint32_t bufsize) {
  int32_t n = __real_tud_msc_read10_cb(lun, lba, offset, buffer, bufsize);
  add({0, lba + offset / 512, bufsize, n, {0x28}});
  return n;
}
int32_t __wrap_tud_msc_write10_cb(uint8_t lun, uint32_t lba, uint32_t offset, uint8_t *buffer, uint32_t bufsize) {
  int32_t n = __real_tud_msc_write10_cb(lun, lba, offset, buffer, bufsize);
  add({0, lba + offset / 512, bufsize, n, {0x2A}});
  return n;
}
void tud_msc_scsi_complete_cb(uint8_t lun, uint8_t const scsi_cmd[16]) {
  Rec r{};
  memcpy(r.cmd, scsi_cmd, 16);
  add(r);
}
}

static void task(void *) {
  WiFiServer server(2323);
  server.begin();
  for (;;) {
    WiFiClient client = server.accept();
    if (!client) { vTaskDelay(pdMS_TO_TICKS(200)); continue; }
    on = true;
    Rec r;
    while (client.connected())
      if (xQueueReceive(queue, &r, pdMS_TO_TICKS(200))) client.write((uint8_t *)&r, sizeof r);
    on = false;
  }
}

void startUsbTrace() { xTaskCreate(task, "usbtrace", 4096, nullptr, 1, nullptr); }
#endif
