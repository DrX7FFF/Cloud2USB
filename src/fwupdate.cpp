#include "fwupdate.h"
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <NetworkClientSecure.h>
#include <mutex>

static const char *REPO = "https://github.com/DrX7FFF/Cloud2USB/releases/";
static std::mutex mtx;
static bool running;
static String status;

static void setStatus(const String &s) { std::lock_guard<std::mutex> l(mtx); status = s; }

// étiquette de la dernière Release (redirection de releases/latest vers releases/tag/<étiquette>), "" si erreur
static String latest(NetworkClientSecure &c) {
  HTTPClient h;
  if (!h.begin(c, String(REPO) + "latest")) return "";
  String l = h.GET() == HTTP_CODE_FOUND ? h.getLocation() : "";
  h.end();
  int i = l.lastIndexOf('/');
  return i < 0 ? "" : l.substring(i + 1);
}

static String update() {
  NetworkClientSecure c;
  c.setInsecure();  // certificat non vérifié (POC)
  String v = latest(c);
  if (v.isEmpty()) return "dernière version introuvable";
  String cur = FW_VERSION;
  if (cur == v || cur.startsWith(v + "-")) return "déjà à jour (" + cur + ")";  // même étiquette, ou commits après elle
  setStatus("Installation de " + v + "…");
  httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);  // fichier servi depuis un autre site
  httpUpdate.update(c, String(REPO) + "download/" + v + "/firmware-" FW_BOARD ".bin");  // redémarre si installée
  return "échec de l'installation de " + v + " (" + httpUpdate.getLastErrorString() + ")";
}

static void run(void *) {
  String r = update();
  {
    std::lock_guard<std::mutex> l(mtx);
    status = "Mise à jour : " + r;
    running = false;
  }
  vTaskDelete(nullptr);
}

void fwUpdateStart() {
  std::lock_guard<std::mutex> l(mtx);
  if (running) return;
  running = true;
  status = "Recherche de la dernière version…";
  xTaskCreate(run, "fwupdate", 12288, nullptr, 1, nullptr);
}

bool fwUpdateRunning() {
  std::lock_guard<std::mutex> l(mtx);
  return running;
}

String fwUpdateStatus() {
  std::lock_guard<std::mutex> l(mtx);
  return status;
}
