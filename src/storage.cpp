#include "storage.h"
#include "card.h"
#include <USB.h>
#include <USBMSC.h>
#include "tusb.h"
#include <diskio.h>
#include <SimpleFTPServer.h>

static USBMSC msc;
static Mode current = Mode::USB;
static FtpServer ftp;
static bool ok;

static bool mountCard() {
  CARD.setPins(SD_PINS);  // CLK, CMD, DAT0, DAT1, DAT2, DAT3 (option de compilation)
  return CARD.begin("/sd", false);
}

// numéro de disque de la carte, non exposé par la bibliothèque
struct CardDrive : decltype(CARD) {
  uint8_t pdrv() { return _pdrv; }
  sdmmc_card_t *card() { return _card; }
};
const sdmmc_card_t *cardInfo() { return ok ? static_cast<CardDrive &>(CARD).card() : nullptr; }

// paquet USB (plusieurs secteurs) transmis en une seule demande à la carte
static int32_t onRead(uint32_t lba, uint32_t offset, void *buffer, uint32_t bufsize) {
  return disk_read(static_cast<CardDrive &>(CARD).pdrv(), (uint8_t *)buffer, lba, bufsize / 512) == RES_OK ? bufsize : -1;
}

static int32_t onWrite(uint32_t lba, uint32_t offset, uint8_t *buffer, uint32_t bufsize) {
  return disk_write(static_cast<CardDrive &>(CARD).pdrv(), buffer, lba, bufsize / 512) == RES_OK ? bufsize : -1;
}

// monte la carte et annonce sa présence et sa taille à la clé USB
static void present() {
  ok = mountCard();
  msc.mediaPresent(ok);
  msc.begin(ok ? CARD.numSectors() : 0, 512);
}

bool startStorage() {
  msc.vendorID("Momoky");
  msc.productID("SD");
  msc.productRevision("1.0");
  msc.onRead(onRead);
  msc.onWrite(onWrite);
  msc.isWritable(true);
  present();
  USB.begin();
  // Laisse l'appareil branché reconnaître la clé avant de lancer le reste (5 s max : simple chargeur).
  for (uint32_t t = millis(); !USB && millis() - t < 5000;) delay(10);
  return ok;
}

void setMode(Mode m) {
  Mode was = current;
  current = m;
  if (was == Mode::WiFi) ftp.end();
  if (m == Mode::USB) {
    CARD.end();
    present();
    tud_connect();
    return;
  }
  if (was == Mode::USB) {
    tud_disconnect();
    CARD.end();  // relit la carte modifiée par l'appareil USB
    ok = mountCard();
  }
  if (m == Mode::WiFi) ftp.begin();
}

Mode mode() { return current; }

bool cardOk() { return ok; }

bool handleFtp() {
  static uint8_t prev;
  if (current != Mode::WiFi) return false;
  uint8_t s = ftp.handleFTP();  // état : commande, transfert (bits 3 à 5), connexion de données
  bool active = s != prev || (s >> 3 & 7);
  prev = s;
  return active;
}
