#include "storage.h"
#include <SD_MMC.h>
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
  SD_MMC.setPins(SD_PINS);  // CLK, CMD, DAT0, DAT1, DAT2, DAT3 (option de compilation)
  return SD_MMC.begin("/sd", false);
}

// numéro de disque de la carte, non exposé par la bibliothèque
struct CardDrive : decltype(SD_MMC) {
  uint8_t pdrv() { return _pdrv; }
  sdmmc_card_t *card() { return _card; }
};
const sdmmc_card_t *cardInfo() { return ok ? static_cast<CardDrive &>(SD_MMC).card() : nullptr; }

// paquet USB (plusieurs secteurs) transmis en une seule demande à la carte
static int32_t onRead(uint32_t lba, uint32_t offset, void *buffer, uint32_t bufsize) {
  return disk_read(static_cast<CardDrive &>(SD_MMC).pdrv(), (uint8_t *)buffer, lba, bufsize / 512) == RES_OK ? bufsize : -1;
}

static int32_t onWrite(uint32_t lba, uint32_t offset, uint8_t *buffer, uint32_t bufsize) {
  return disk_write(static_cast<CardDrive &>(SD_MMC).pdrv(), buffer, lba, bufsize / 512) == RES_OK ? bufsize : -1;
}

// monte la carte et annonce sa présence et sa taille à la clé USB
static void present() {
  ok = mountCard();
  msc.mediaPresent(ok);
  msc.begin(ok ? SD_MMC.numSectors() : 0, 512);
}

void startStorage() {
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
}

void setMode(Mode m) {
  Mode was = current;
  current = m;
  if (was == Mode::WiFi) ftp.end();
  if (m == Mode::USB) {
    SD_MMC.end();
    present();
    tud_connect();
    return;
  }
  if (was == Mode::USB) {
    tud_disconnect();
    SD_MMC.end();  // relit la carte modifiée par l'appareil USB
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
