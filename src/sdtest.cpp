#include "sdtest.h"
#include <SD_MMC.h>
#include <esp_timer.h>
#include <mutex>

static const uint32_t SIZE = 8 * 1048576;
static const char *PATH = "/_Momoky_/test.bin";
static uint32_t buf[1024], rd[1024];  // blocs de 4 Ko
static std::mutex mtx;
static bool running;
static String status;

static void setStatus(const String &s) { std::lock_guard<std::mutex> l(mtx); status = s; }

// données différentes à chaque position
static void fill(uint32_t pos) { for (int i = 0; i < 1024; i++) buf[i] = (pos / 4 + i) * 2654435761u; }

static String mb(uint32_t pos) { return String(pos / 1048576.0, 1) + " Mo"; }
static String speed(int64_t us) { return String(SIZE * 1e6 / 1048576 / us, 2) + " Mo/s"; }

static String test() {
  SD_MMC.mkdir("/_Momoky_");
  File f = SD_MMC.open(PATH, FILE_WRITE);
  if (!f) return "fichier de test impossible à créer";
  uint32_t pos = 0;
  int64_t t = esp_timer_get_time();
  for (; pos < SIZE; pos += sizeof buf) {
    fill(pos);
    if (f.write((uint8_t *)buf, sizeof buf) != sizeof buf) break;
    setStatus("Écriture " + String((pos + sizeof buf) * 100 / SIZE) + " %");
  }
  f.close();
  int64_t tw = esp_timer_get_time() - t;
  if (pos < SIZE) return "erreur d'écriture à " + mb(pos);
  f = SD_MMC.open(PATH, FILE_READ);
  if (!f) return "fichier de test impossible à relire";
  t = esp_timer_get_time();
  for (pos = 0; pos < SIZE; pos += sizeof rd) {
    if (f.read((uint8_t *)rd, sizeof rd) != sizeof rd) break;
    fill(pos);
    if (memcmp(rd, buf, sizeof rd)) break;
    setStatus("Lecture " + String((pos + sizeof rd) * 100 / SIZE) + " %");
  }
  int64_t tr = esp_timer_get_time() - t;
  f.close();
  if (pos < SIZE) return "erreur à la relecture à " + mb(pos);
  return "écriture " + speed(tw) + ", lecture " + speed(tr) + " (lecture théorique max 2.5 Mo/s)";
}

static void run(void *) {
  String r = test();
  SD_MMC.remove(PATH);
  {
    std::lock_guard<std::mutex> l(mtx);
    status = "Test de la carte SD : " + r;
    running = false;
  }
  vTaskDelete(nullptr);
}

void sdTestStart() {
  std::lock_guard<std::mutex> l(mtx);
  if (running) return;
  running = true;
  status = "";
  xTaskCreate(run, "sdtest", 8192, nullptr, 1, nullptr);
}

bool sdTestRunning() {
  std::lock_guard<std::mutex> l(mtx);
  return running;
}

String sdTestStatus() {
  std::lock_guard<std::mutex> l(mtx);
  return status;
}
