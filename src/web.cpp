#include "web.h"
#include "settings.h"
#include "storage.h"
#include "emb.h"
#include "sdtest.h"
#include "mail.h"
#include "fwupdate.h"
#include <WebServer.h>
#include <WiFi.h>
#include <esp_wifi.h>

static WebServer server(80);

static String esc(String v) {
  v.replace("&", "&amp;");
  v.replace("\"", "&quot;");
  v.replace("<", "&lt;");
  return v;
}

static String page(const String &tab, const String &body, bool refresh = false) {
  String h = "<!doctype html><meta name=viewport content='width=device-width'><title>Cloud2USB</title>";
  if (refresh) h += "<meta http-equiv=refresh content=2>";
  h += "<style>nav{display:flex;gap:4px}nav a{flex:1;text-align:center;padding:8px;background:#ddd;color:#000;text-decoration:none;border-radius:6px}"
       "nav a.on{background:#1565c0;color:#fff}"
       "svg{width:36px;height:36px;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round;vertical-align:middle}"
       ".g{color:#2e9e3e}.x{color:#999;stroke-width:1.3}.s{width:20px;height:20px}.o{color:#999}"
       ".b{display:flex;gap:24px}.m svg{margin-bottom:8px}.m{flex:1;max-width:220px;background:none;border:1px solid #bbb;border-radius:12px;padding:14px 4px;font-size:1.1em}"
       ".m.on{border:3px solid #2e9e3e;padding:12px 2px}</style>"
       "<svg style=display:none><symbol id=u viewBox='0 0 24 24'><path d='M12 2v16M12 14l-5-3V8M12 11l5-3V6'/><circle cx=12 cy=20 r=2 /><circle cx=7 cy=7 r=1.5 /><rect x=15.5 y=3 width=3 height=3 /></symbol>"
       "<symbol id=d viewBox='0 0 24 24'><path d='M3 6h6l2 2h10v11H3z'/></symbol>"
       "<symbol id=y viewBox='0 0 24 24'><path d='M20 12a8 8 0 0 1-14 5.3M4 12a8 8 0 0 1 14-5.3M18 3v4h-4M6 21v-4h4'/></symbol></svg><h1>Cloud2USB</h1>";
  if (!cardOk()) h += "<h2 style=color:red>Erreur carte Micro SD</h2>";
  h += "<nav>";
  for (auto t : {std::make_pair("/", "Accueil"), std::make_pair("/reglage", "Réglage"), std::make_pair("/wifi", "WiFi")})
    h += String("<a href=") + t.first + (tab == t.first ? " class=on>" : ">") + t.second + "</a>";
  return h + "</nav>" + body;
}

// icône verte ou grise
static String ico(const char *id, bool on) { return String("<svg class=") + (on ? "g" : "x") + "><use href=#" + id + "></svg>"; }

static void pageHome() {
  bool idle = embState() == EmbState::Idle, usb = mode() == Mode::USB;
  String h = "<p>Choisir le mode :</p>";
  String off = idle ? "" : " disabled";
  h += "<form method=post action=/mode><p class=b><button name=m value=usb title='Mode USB' class='m" + String(usb ? " on'" : "'") + off + ">" + ico("u", true) + ico("d", false) + ico("y", false) + "<br>Mode USB</button>"
       "<button name=m value=wifi title='Mode WiFi' class='m" + String(usb ? "'" : " on'") + off + ">" + ico("u", false) + ico("d", true) + ico("y", true) + "<br>Mode WiFi</button></p></form>";
  String c = usb ? "x s" : "g s", p = usb ? "<p class=o>" : "<p>";
  h += p + "<svg class='" + c + "'><use href=#d></svg> FTP :<br>ftp://" + String(WiFi.getHostname()) + ".local<br>authentification anonyme</p>";
  h += p + "<svg class='" + c + "'><use href=#y></svg> Télécharger les achats :</p>";
  if (idle) h += "<form method=post action=/emb/start><p><button" + String(usb ? " disabled" : "") + ">Démarrer</button></p></form>";
  if (embState() == EmbState::WaitCode)
    h += "<form method=post action=/emb/code><p>Code reçu<br><input name=code inputmode=numeric autocomplete=one-time-code></p>"
         "<p><button>Valider</button></p></form>";
  String st = embStatus();
  if (st.length()) h += "<pre>" + esc(st) + "</pre>";
  server.send(200, "text/html; charset=utf-8", page("/", h, embState() == EmbState::Running));
}

static String sdInfo() {
#ifdef SD_NATIVE
  const sdmmc_card_t *c = cardInfo();
  if (!c) return "<p>Pas de carte</p>";
  return "<p>Nom : " + esc(String(c->cid.name)) + ", fabricant n° " + String(c->cid.mfg_id) +
    ", fabriquée en " + String(c->cid.date & 0xF) + "/" + String(2000 + (c->cid.date >> 4)) +
    "<br>Capacité : " + String((double)c->csd.capacity * c->csd.sector_size / 1e9, 1) + " Go"
    "<br>Bus : " + String(c->host.get_bus_width(c->host.slot)) + " ligne(s) à " + String(c->real_freq_khz / 1000) +
    " MHz (maximum de la carte : " + String(c->max_freq_khz / 1000) + " MHz)"
    "<br>Unité d'allocation : " + String(c->ssr.alloc_unit_kb) + " Ko</p>";
#else
  return "";
#endif
}

static void pageSettings() {
  String h = embState() != EmbState::Idle ? String("<p>Téléchargement en cours.</p>") :
    "<h2>EmbLibrary</h2><form method=post action=/emb/save>"
    "<p>E-mail<br><input name=email type=email value=\"" + esc(settings.email) + "\"></p>"
    "<p>Adresse du site (vide = " + String(EMB_SITE) + ")<br><input name=site placeholder=\"" + EMB_SITE + "\" value=\"" + esc(settings.site) + "\"></p>"
    "<p>Depuis (AAAA-MM-JJ, avancé à chaque téléchargement)<br><input name=since value=\"" + esc(settings.since) + "\"></p>"
    "<p>Dossier des nouvelles commandes<br><input name=dir value=\"" + esc(settings.dir) + "\"></p>"
    "<p><button>Enregistrer</button></p></form>"
    "<h2>E-mail</h2><form method=post action=/mail/save>"
    "<p>Serveur IMAP (ex. imap.gmx.net)<br><input name=imap value=\"" + esc(settings.imap) + "\"></p>"
    "<p>Boîte mail recevant le code (vide = code saisi à la main)<br><input name=mailuser type=email value=\"" + esc(settings.mailUser) + "\"></p>"
    "<p>Mot de passe de la boîte (vide = inchangé)<br><input name=mailpass type=password></p>"
    "<p><button>Enregistrer</button></p></form>"
    "<form method=post action=/mail/check><p>Connexion à la boîte : <button" + (mailCheckRunning() ? " disabled" : "") + ">Vérifier</button></p></form>"
    "<p>" + esc(mailCheckStatus()) + "</p>"
    "<h2>Expert</h2><form method=post action=/emb/journal><p>Journal détaillé (/_Cloud2USB_/journal.txt) : " + String(embJournal() ? "activé" : "désactivé") +
    " <button>" + (embJournal() ? "Désactiver" : "Activer") + "</button></p></form>";
  time_t t = time(nullptr);
  char d[32] = "non synchronisée";
  if (t > 1700000000) strftime(d, sizeof d, "%d/%m/%Y %H:%M:%S", localtime(&t));
  h = "<h2>Programme</h2><p>Version " FW_VERSION "</p>"
    "<form method=post action=/fwupdate><p><button" + String(mode() == Mode::USB || fwUpdateRunning() ? " disabled" : "") + ">Rechercher une mise à jour</button>" +
    (fwUpdateFound().length() && !fwUpdateRunning() ? " <button name=install value=1>Installer " + esc(fwUpdateFound()) + "</button>" : String()) + " (mode WiFi)</p></form>"
    "<p>" + esc(fwUpdateStatus()) + "</p>"
    "<h2>Micro SD</h2>" + sdInfo() +
    "<form method=post action=/sdtest><p>Test de la carte SD (8 Mo, mode WiFi) : <button" + (mode() == Mode::USB || sdTestRunning() ? " disabled" : "") + ">Lancer</button></p></form>"
    "<p>" + esc(sdTestStatus()) + "</p>"
    "<h2>Heure</h2><p>" + String(d) + "</p>"
    "<h2>Mode</h2><form method=post action=/usbreturn><p>Retour en mode USB après (minutes sans activité en mode WiFi, 0 = jamais)<br>"
    "<input name=min type=number min=0 max=999 value=" + String(settings.usbReturn) + "> <button>Enregistrer</button></p></form>" + h +
    "<h2>Remise à zéro</h2><form method=post action=/reset onsubmit=\"return confirm('Effacer le Wi-Fi et les réglages ?')\">"
    "<p>Effacer le Wi-Fi et tous les réglages, puis redémarrer : <button>Remettre à zéro</button></p></form>";
  server.send(200, "text/html; charset=utf-8", page("/reglage", h, sdTestRunning() || mailCheckRunning() || fwUpdateRunning()));
}

static void pageWifi() {
  wifi_config_t c{};
  esp_wifi_get_config(WIFI_IF_STA, &c);  // réseau mémorisé par le pilote Wi-Fi
  server.send(200, "text/html; charset=utf-8", page("/wifi",
    "<form method=post action=/save>"
    "<p>Adresse MAC : " + WiFi.macAddress() + "</p>"
    "<p>Signal reçu : " + String(WiFi.RSSI()) + " dBm</p>"
    "<p>Nom de l'appareil (vide = Cloud2USB-XXXXXX)<br><input name=name value=\"" + esc(settings.name) + "\"></p>"
    "<p>Nom du réseau<br><input name=ssid value=\"" + esc(String(c.sta.ssid, strnlen((char *)c.sta.ssid, sizeof c.sta.ssid))) + "\"></p>"
    "<p>Mot de passe (vide = inchangé)<br><input name=pass type=password></p>"
    "<p><label><input type=radio name=ipmode value=dhcp onchange=f()" + (settings.fixedIp ? "" : " checked") + "> DHCP (IP automatique)</label><br>"
    "<label><input type=radio name=ipmode value=static id=st onchange=f()" + (settings.fixedIp ? " checked" : "") + "> IP statique</label></p>"
    "<p>IP<br><input class=ip name=ip value=" + WiFi.localIP().toString() + "></p>"
    "<p>Masque<br><input class=ip name=mask value=" + WiFi.subnetMask().toString() + "></p>"
    "<p>Passerelle (et DNS)<br><input class=ip name=gw value=" + WiFi.gatewayIP().toString() + "></p>"
    "<p><button>Enregistrer</button></p></form>"
    "<script>function f(){for(const e of document.querySelectorAll('.ip'))e.disabled=!st.checked}f()</script>"));
}

static void back(const char *tab) {
  server.sendHeader("Location", tab);
  server.send(303);
}

static void home() { back("/"); }

static void embSave() {
  if (embState() == EmbState::Idle) {  // sinon « Depuis » avancé par le téléchargement en cours
    settings.email = server.arg("email");
    settings.site = server.arg("site");
    settings.since = server.arg("since");
    settings.dir = server.arg("dir");
    saveSettings();
  }
  back("/reglage");
}

static void mailSave() {
  if (embState() == EmbState::Idle && !mailCheckRunning()) {  // sinon boîte en cours de lecture
    settings.imap = server.arg("imap");
    settings.mailUser = server.arg("mailuser");
    if (server.arg("mailpass").length()) settings.mailPass = server.arg("mailpass");
    saveSettings();
  }
  back("/reglage");
}

static void mailCheckPage() {
  if (embState() == EmbState::Idle) mailCheckStart();
  back("/reglage");
}

static void embStartPage() {
  if (mode() == Mode::Network && !sdTestRunning()) embStart();
  home();
}

static void sdTestPage() {
  if (mode() == Mode::Network && embState() == EmbState::Idle) sdTestStart();
  back("/reglage");
}

static void fwUpdatePage() {
  if (mode() == Mode::Network && embState() == EmbState::Idle && !sdTestRunning()) fwUpdateStart(server.hasArg("install") && fwUpdateFound().length());
  back("/reglage");
}

static void usbReturnPage() {
  settings.usbReturn = constrain(server.arg("min").toInt(), 0, 999);
  saveSettings();
  back("/reglage");
}

static void embJournalPage() {
  embSetJournal(!embJournal());
  back("/reglage");
}

static void embCodePage() {
  embCode(server.arg("code"));
  home();
}

static void saveAndRestart() {
  settings.name = server.arg("name");
  settings.fixedIp = server.arg("ipmode") == "static" && settings.ip.fromString(server.arg("ip")) && settings.mask.fromString(server.arg("mask")) && settings.gw.fromString(server.arg("gw"));
  saveSettings();
  wifi_config_t c{};
  esp_wifi_get_config(WIFI_IF_STA, &c);
  strncpy((char *)c.sta.ssid, server.arg("ssid").c_str(), sizeof c.sta.ssid);
  if (server.arg("pass").length()) strncpy((char *)c.sta.password, server.arg("pass").c_str(), sizeof c.sta.password);
  WiFi.enableSTA(true);  // le pilote n'accepte le réseau que si la connexion à une box est active (pas en point d'accès seul)
  esp_wifi_set_config(WIFI_IF_STA, &c);  // mémorisé par le pilote Wi-Fi
  server.send(200, "text/html; charset=utf-8", "Enregistré, redémarrage…");
  delay(500);
  ESP.restart();
}

static void resetPage() {
  clearSettings();
  esp_wifi_restore();  // efface le réseau mémorisé par le pilote Wi-Fi
  server.send(200, "text/html; charset=utf-8", "Remis à zéro, redémarrage…");
  delay(500);
  ESP.restart();
}

static void setModePage() {
  Mode m = server.arg("m") == "wifi" ? Mode::Network : Mode::USB;
  if (embState() == EmbState::Idle && !sdTestRunning() && m != mode()) setMode(m);  // jamais pendant un téléchargement ou un test
  home();
}

void startWeb() {
  server.on("/mode", HTTP_POST, setModePage);
  server.on("/", HTTP_GET, pageHome);
  server.on("/reglage", HTTP_GET, pageSettings);
  server.on("/wifi", HTTP_GET, pageWifi);
  server.on("/save", HTTP_POST, saveAndRestart);
  server.on("/emb/save", HTTP_POST, embSave);
  server.on("/emb/start", HTTP_POST, embStartPage);
  server.on("/emb/code", HTTP_POST, embCodePage);
  server.on("/emb/journal", HTTP_POST, embJournalPage);
  server.on("/mail/save", HTTP_POST, mailSave);
  server.on("/mail/check", HTTP_POST, mailCheckPage);
  server.on("/sdtest", HTTP_POST, sdTestPage);
  server.on("/fwupdate", HTTP_POST, fwUpdatePage);
  server.on("/usbreturn", HTTP_POST, usbReturnPage);
  server.on("/reset", HTTP_POST, resetPage);
  server.begin();
}

void handleWeb() { server.handleClient(); }
