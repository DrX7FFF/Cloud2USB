#include <Arduino.h>
#include <esp_heap_caps.h>
#include "settings.h"
#include <ESPmDNS.h>
#include "web.h"
#include "storage.h"
#include <ArduinoOTA.h>
#include <WiFi.h>
#include "led.h"
#include "emb.h"
#include "sdtest.h"
#include "usbtrace.h"
#include "screen.h"

void setup() {
#ifdef TLS_EXTMEM
  heap_caps_malloc_extmem_enable(256);  // réservations dès 256 o en PSRAM : mémoire interne gardée pour la connexion chiffrée (TLS)
#endif
  startLed();
  startStorage();
  loadSettings();
  startScreen();
  // Connexion à la box (réseau mémorisé par le pilote Wi-Fi), sinon point d'accès "Cloud2USB"
  WiFi.setHostname(deviceName().c_str());
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);  // pas d'économie d'énergie : débit Wi-Fi (appareil sur secteur)
  if (settings.fixedIp) WiFi.config(settings.ip, settings.gw, settings.mask, settings.gw);
  if (WiFi.begin() == WL_CONNECT_FAILED || WiFi.waitForConnectResult(15000) != WL_CONNECTED) {
    WiFi.mode(WIFI_AP);
    WiFi.softAP("Cloud2USB");
  }
  configTzTime("CET-1CEST,M3.5.0,M10.5.0/3", "pool.ntp.org");  // heure NTP, heure de Paris
  MDNS.begin(WiFi.getHostname());
  startWeb();
  startUsbTrace();
  ArduinoOTA.setMdnsEnabled(false);  // mDNS déjà lancé par le réseau
  ArduinoOTA.begin();  // mise à jour par Wi-Fi depuis PlatformIO (espota)
  ledReady();
}

void loop() {
  handleWeb();
  handleScreen();
  ArduinoOTA.handle();
  static bool syncing;  // mode Synchro : synchro lancée, retour en mode USB à la fin
  if (mode() == Mode::Sync && !syncing) syncing = true, embStart();
  else if (syncing && embState() == EmbState::Idle) syncing = false, setMode(Mode::USB);
  static uint32_t idle;  // début de l'inactivité en mode WiFi
  if (handleFtp() || mode() != Mode::WiFi || sdTestRunning()) idle = millis();
  else if (settings.usbReturn && millis() - idle >= settings.usbReturn * 60000UL) setMode(Mode::USB);  // coupe aussi le FTP (221 Goodbye au client)
}
