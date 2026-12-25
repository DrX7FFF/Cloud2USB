#include "web.h"
#include "settings.h"
#include "storage.h"
#include "emb.h"
#include "sdtest.h"
#include "mail.h"
#include "fwupdate.h"
#include "screen.h"
#include "modes.h"
#include <esp_http_server.h>
#include <ArduinoJson.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <mutex>
#include <vector>

// Page unique (onglets côté navigateur, une adresse par onglet) ; état reçu et actions envoyées par le WebSocket /ws.
static const char PAGE[] = R"rawliteral(<!doctype html><meta charset=utf-8><meta name=viewport content='width=device-width'><title>Cloud2USB</title>
<style>nav{display:flex;gap:4px}nav a{flex:1;text-align:center;padding:8px;background:#ddd;color:#000;text-decoration:none;border-radius:6px}
nav a.on{background:#1565c0;color:#fff}
svg{width:36px;height:36px;fill:none;stroke:currentColor;stroke-width:2;stroke-linecap:round;stroke-linejoin:round;vertical-align:middle}
.b{display:flex;gap:24px}.m svg{margin-bottom:8px}.m{flex:1;max-width:220px;background:none;border:1px solid #bbb;border-radius:12px;padding:14px 4px;font-size:1.1em}
.l{white-space:pre-line}</style>
<svg style=display:none><symbol id=u viewBox='0 0 24 24'><path d='M12 2v16M12 14l-5-3V8M12 11l5-3V6'/><circle cx=12 cy=20 r=2 /><circle cx=7 cy=7 r=1.5 /><rect x=15.5 y=3 width=3 height=3 /></symbol>
<symbol id=d viewBox='0 0 24 24'><path d='M3 6h6l2 2h10v11H3z'/></symbol>
<symbol id=y viewBox='0 0 24 24'><path d='M20 12a8 8 0 0 1-14 5.3M4 12a8 8 0 0 1 14-5.3M18 3v4h-4M6 21v-4h4'/></symbol></svg>
<h1>Cloud2USB</h1>
<p id=off style=color:#c00>Connexion à l'appareil…</p>
<h2 id=sderr style=color:red hidden>Erreur carte Micro SD</h2>
<nav><a href=/>Accueil</a><a href=/reglage>Réglage</a></nav>

<section id=t0>
<p class=b id=modes></p>
<p id=ftp>FTP :<br><span id=ftpurl></span><br>authentification anonyme</p>
<div id=codebox><p>Code reçu<br><input id=code inputmode=numeric autocomplete=one-time-code></p>
<p><button onclick="send({a:'code',code:v('code')});$('code').value=''">Valider</button></p></div>
<pre id=emb></pre>
</section>

<section id=t1>
<h2>Programme</h2><p>Version <span id=ver></span></p>
<p><button id=fwchk onclick="send({a:'fw'})">Rechercher une mise à jour</button> <button id=fwinst onclick="send({a:'fw',install:1})"></button> (mode <span data-n=2></span>)</p>
<p id=fwst></p>
<h2>Micro SD</h2><p id=sdinfo class=l></p>
<p>Test de la carte SD (8 Mo, mode <span data-n=2></span>) : <button id=sdt onclick="send({a:'sdtest'})">Lancer</button></p><p id=sdst></p>
<div id=lcd><h2>Écran</h2><p><label><input type=checkbox id=flip onchange="send({a:'flip',on:this.checked})"> Écran retourné</label></p>
<p>Extinction en mode <span data-n=0></span> après (secondes sans appui)<br><input id=screenoff type=number min=1 max=9999> <button onclick="send({a:'screenoff',s:+v('screenoff')})">Enregistrer</button></p></div>
<h2>Heure</h2><p id=time></p>
<h2>Mode</h2><p>Retour en mode <span data-n=0></span> après (minutes sans activité en mode <span data-n=2></span>, 0 = jamais)<br>
<input id=usbreturn type=number min=0 max=999> <button onclick="send({a:'usbreturn',min:+v('usbreturn')})">Enregistrer</button></p>
<p id=embbusy>Synchro en cours.</p>
<div id=embset>
<h2>EmbLibrary</h2>
<p>E-mail<br><input id=email type=email></p>
<p>Adresse du site (vide = <span id=siteph></span>)<br><input id=site></p>
<p>Depuis (AAAA-MM-JJ, avancé à chaque synchro)<br><input id=since></p>
<p>Dossier des nouvelles commandes<br><input id=dir></p>
<p><button onclick="send({a:'emb',email:v('email'),site:v('site'),since:v('since'),dir:v('dir')})">Enregistrer</button></p>
<p>Session mémorisée : <button onclick="send({a:'embclear'})">Effacer la session</button></p>
<h2>E-mail</h2>
<p>Serveur IMAP (ex. imap.gmx.net)<br><input id=imap></p>
<p>Boîte mail recevant le code (vide = code saisi à la main)<br><input id=mailuser type=email></p>
<p>Mot de passe de la boîte (vide = inchangé)<br><input id=mailpass type=password></p>
<p><button onclick="send({a:'mail',imap:v('imap'),mailuser:v('mailuser'),mailpass:v('mailpass')});$('mailpass').value=''">Enregistrer</button></p>
<p>Connexion à la boîte : <button id=mchk onclick="send({a:'mailcheck'})">Vérifier</button></p><p id=mailst></p>
<h2>Expert</h2><p>Journal détaillé (/_Cloud2USB_/journal.txt) : <span id=jst></span> <button id=jbtn onclick="send({a:'journal',on:!s.journal})"></button></p>
</div>
<h2>WiFi</h2>
<p>Adresse MAC : <span id=mac></span></p>
<p>Signal reçu : <span id=rssi></span> dBm</p>
<p>Nom de l'appareil (vide = Cloud2USB-XXXXXX)<br><input id=name></p>
<p>Nom du réseau<br><input id=ssid></p>
<p>Mot de passe (vide = inchangé)<br><input id=pass type=password></p>
<p><label><input type=radio name=ipmode id=dhcp onchange=ipf()> DHCP (IP automatique)</label><br>
<label><input type=radio name=ipmode id=fixed onchange=ipf()> IP statique</label></p>
<p>IP<br><input class=ip id=ip></p>
<p>Masque<br><input class=ip id=mask></p>
<p>Passerelle (et DNS)<br><input class=ip id=gw></p>
<p><button onclick="send({a:'wifi',name:v('name'),ssid:v('ssid'),pass:v('pass'),fixed:$('fixed').checked,ip:v('ip'),mask:v('mask'),gw:v('gw')});bye('Enregistré, redémarrage…')">Enregistrer</button></p>
<h2>Remise à zéro</h2><p>Effacer le Wi-Fi et tous les réglages, puis redémarrer :
<button onclick="confirm('Effacer le Wi-Fi et les réglages ?')&&(send({a:'reset'}),bye('Remis à zéro, redémarrage…'))">Remettre à zéro</button></p>
</section>


<script>
const $=id=>document.getElementById(id),v=id=>$(id).value,P=['/','/reglage'],prev={};
let ws,s={};
function send(o){if(ws&&ws.readyState==1)ws.send(JSON.stringify(o))}
function tab(){const p=P.includes(location.pathname)?location.pathname:'/';
 document.querySelectorAll('nav a').forEach(a=>a.className=a.getAttribute('href')==p?'on':'');
 P.forEach((t,i)=>$('t'+i).hidden=t!=p)}
document.querySelector('nav').onclick=e=>{if(e.target.tagName=='A'){e.preventDefault();history.pushState(0,'',e.target.getAttribute('href'));tab()}};
onpopstate=tab;tab();
function ipf(){document.querySelectorAll('.ip').forEach(e=>e.disabled=!$('fixed').checked)}
// champ réécrit seulement quand la valeur de l'appareil change (saisie en cours gardée)
function val(id,x){if(prev[id]!==x){prev[id]=x;const e=$(id);e.type=='checkbox'||e.type=='radio'?e.checked=x:e.value=x}}
function txt(id,x){$(id).textContent=x}
function bye(m){bye.m=m;$('off').hidden=false;txt('off',m)}
function show(d){s=d;
 $('sderr').hidden=d.card;
 if(!$('modes').children.length)d.modes.forEach((m,i)=>{const b=document.createElement('button');b.className='m';
  b.innerHTML="<svg><use href=#"+'uyd'[i]+"></svg><br><b>"+m[0]+"</b>";b.onclick=()=>send({a:'mode',m:i});$('modes').append(b)});
 [...$('modes').children].forEach((b,i)=>{const c=d.modes[i][1];b.disabled=d.lock;b.style.cssText=i==d.mode?'border:3px solid '+c+';padding:12px 2px;color:'+c:''});
 document.querySelectorAll('[data-n]').forEach(e=>e.textContent=d.modes[e.dataset.n][0]);
 $('ftp').hidden=d.mode!=2;txt('ftpurl','ftp://'+d.host+'.local');
 $('codebox').hidden=d.emb!='code';
 txt('emb',d.embst);$('emb').hidden=!d.embst;
 txt('ver',d.v);$('fwchk').disabled=d.mode!=2||d.fwrun;$('fwinst').hidden=!d.fwfound||d.fwrun;txt('fwinst','Installer '+d.fwfound);txt('fwst',d.fwst);
 txt('sdinfo',d.sdinfo);$('sdt').disabled=d.mode!=2||d.sdrun;txt('sdst',d.sdst);
 $('lcd').hidden=!d.lcd;val('flip',!!d.flip);val('screenoff',d.screenoff);txt('time',d.time);val('usbreturn',d.usbreturn);
 $('embset').hidden=d.emb!='idle';$('embbusy').hidden=d.emb=='idle';
 ['email','site','since','dir','imap','mailuser','name','ssid','ip','mask','gw'].forEach(k=>val(k,d[k]));
 txt('siteph',d.siteph);$('site').placeholder=d.siteph;
 $('mchk').disabled=d.mailrun;txt('mailst',d.mailst);txt('jst',d.journal?'activé':'désactivé');txt('jbtn',d.journal?'Désactiver':'Activer');
 txt('mac',d.mac);txt('rssi',d.rssi);val('fixed',d.fixed);val('dhcp',!d.fixed);ipf()}
function connect(){ws=new WebSocket('ws://'+location.host+'/ws');
 ws.onopen=()=>{$('off').hidden=true;bye.m=''};
 ws.onmessage=e=>show(JSON.parse(e.data));
 ws.onclose=()=>{$('off').hidden=false;txt('off',bye.m||'Connexion à l\'appareil perdue, reconnexion…');setTimeout(connect,2000)}}
connect();
</script>)rawliteral";

static httpd_handle_t server;
static std::mutex mtx;
static std::vector<String> inbox;  // actions reçues, traitées dans loop()
static String out;                 // dernier état envoyé (JSON)
static volatile bool fresh;        // navigateur connecté : état à renvoyer

static String hex(uint32_t c) {
  char b[8];
  snprintf(b, sizeof b, "#%06lX", (unsigned long)c);
  return b;
}

static String sdInfo() {
#ifdef SD_NATIVE
  const sdmmc_card_t *c = cardInfo();
  if (!c) return "Pas de carte";
  return "Nom : " + String(c->cid.name) + ", fabricant n° " + String(c->cid.mfg_id) +
    ", fabriquée en " + String(c->cid.date & 0xF) + "/" + String(2000 + (c->cid.date >> 4)) +
    "\nCapacité : " + String((double)c->csd.capacity * c->csd.sector_size / 1e9, 1) + " Go"
    "\nBus : " + String(c->host.get_bus_width(c->host.slot)) + " ligne(s) à " + String(c->real_freq_khz / 1000) +
    " MHz (maximum de la carte : " + String(c->max_freq_khz / 1000) + " MHz)"
    "\nUnité d'allocation : " + String(c->ssr.alloc_unit_kb) + " ko";
#else
  return "";
#endif
}

static String state() {
  JsonDocument d;
  Mode m = mode();
  d["v"] = FW_VERSION;
  d["card"] = cardOk();
  d["host"] = WiFi.getHostname();
  d["mode"] = int(m);
  for (Mode x : {Mode::USB, Mode::Sync, Mode::WiFi}) {
    JsonArray a = d["modes"].add<JsonArray>();
    a.add(modeName(x));
    a.add(hex(modeColor(x)));
  }
  d["lock"] = m == Mode::Sync || sdTestRunning() || fwUpdateRunning();  // changement de mode bloqué
  EmbState e = embState();
  d["emb"] = e == EmbState::Idle ? "idle" : e == EmbState::Running ? "run" : "code";
  d["embst"] = embStatus();
  d["journal"] = embJournal();
  d["mailrun"] = mailCheckRunning();
  d["mailst"] = mailCheckStatus();
  d["sdrun"] = sdTestRunning();
  d["sdst"] = sdTestStatus();
  d["sdinfo"] = sdInfo();
  d["fwrun"] = fwUpdateRunning();
  d["fwst"] = fwUpdateStatus();
  d["fwfound"] = fwUpdateFound();
#ifdef LCD_PINS
  d["lcd"] = true;
  d["flip"] = settings.flip;
  d["screenoff"] = settings.screenOff;
#endif
  time_t t = time(nullptr);
  char tm[32] = "non synchronisée";
  if (t > 1700000000) strftime(tm, sizeof tm, "%d/%m/%Y %H:%M:%S", localtime(&t));
  d["time"] = tm;
  d["usbreturn"] = settings.usbReturn;
  d["email"] = settings.email;
  d["site"] = settings.site;
  d["siteph"] = EMB_SITE;
  d["since"] = settings.since;
  d["dir"] = settings.dir;
  d["imap"] = settings.imap;
  d["mailuser"] = settings.mailUser;
  wifi_config_t c{};
  esp_wifi_get_config(WIFI_IF_STA, &c);  // réseau mémorisé par le pilote Wi-Fi
  d["ssid"] = String((char *)c.sta.ssid, strnlen((char *)c.sta.ssid, sizeof c.sta.ssid));
  d["mac"] = WiFi.macAddress();
  d["rssi"] = WiFi.RSSI();
  d["name"] = settings.name;
  d["fixed"] = settings.fixedIp;
  d["ip"] = WiFi.localIP().toString();
  d["mask"] = WiFi.subnetMask().toString();
  d["gw"] = WiFi.gatewayIP().toString();
  String s;
  serializeJson(d, s);
  return s;
}

static void restart() {
  delay(500);
  ESP.restart();
}

static void act(JsonDocument &d) {
  String a = d["a"] | "";
  bool idle = embState() == EmbState::Idle;
  if (a == "mode") {
    Mode m = Mode(constrain(d["m"] | 0, 0, 2));
    if (mode() != Mode::Sync && !sdTestRunning() && !fwUpdateRunning() && m != mode()) setMode(m);  // jamais pendant une synchro, un test ou une mise à jour
  } else if (a == "code") embCode(d["code"] | "");
  else if (a == "emb" && idle) {  // sinon « Depuis » avancé par la synchro en cours
    settings.email = d["email"] | "";
    settings.site = d["site"] | "";
    settings.since = d["since"] | "";
    settings.dir = d["dir"] | "";
    saveSettings();
  } else if (a == "mail" && idle && !mailCheckRunning()) {  // sinon boîte en cours de lecture
    settings.imap = d["imap"] | "";
    settings.mailUser = d["mailuser"] | "";
    String p = d["mailpass"] | "";
    if (p.length()) settings.mailPass = p;
    saveSettings();
  } else if (a == "mailcheck" && idle) mailCheckStart();
  else if (a == "journal") embSetJournal(d["on"] | false);
  else if (a == "embclear" && idle) embClearSession();
  else if (a == "sdtest" && mode() == Mode::WiFi) sdTestStart();
  else if (a == "fw" && mode() == Mode::WiFi && !sdTestRunning()) fwUpdateStart((d["install"] | 0) && fwUpdateFound().length());
  else if (a == "usbreturn") {
    settings.usbReturn = constrain(d["min"] | 0, 0, 999);
    saveSettings();
  }
#ifdef LCD_PINS
  else if (a == "flip") {
    settings.flip = d["on"] | false;
    saveSettings();
    screenOrientation();
  } else if (a == "screenoff") {
    settings.screenOff = constrain(d["s"] | 30, 1, 9999);
    saveSettings();
  }
#endif
  else if (a == "wifi") {
    settings.name = d["name"] | "";
    settings.fixedIp = (d["fixed"] | false) && settings.ip.fromString(d["ip"] | "") && settings.mask.fromString(d["mask"] | "") && settings.gw.fromString(d["gw"] | "");
    saveSettings();
    wifi_config_t c{};
    esp_wifi_get_config(WIFI_IF_STA, &c);
    strncpy((char *)c.sta.ssid, d["ssid"] | "", sizeof c.sta.ssid);
    String p = d["pass"] | "";
    if (p.length()) strncpy((char *)c.sta.password, p.c_str(), sizeof c.sta.password);
    WiFi.enableSTA(true);  // le pilote n'accepte le réseau que si la connexion à une box est active (pas en point d'accès seul)
    esp_wifi_set_config(WIFI_IF_STA, &c);  // mémorisé par le pilote Wi-Fi
    restart();
  } else if (a == "reset") {
    clearSettings();
    esp_wifi_restore();  // efface le réseau mémorisé par le pilote Wi-Fi
    restart();
  }
}

static esp_err_t pageGet(httpd_req_t *r) {
  httpd_resp_set_type(r, "text/html; charset=utf-8");
  return httpd_resp_send(r, PAGE, sizeof PAGE - 1);
}

static esp_err_t wsHandler(httpd_req_t *r) {
  if (r->method == HTTP_GET) return fresh = true, ESP_OK;  // nouvelle connexion
  httpd_ws_frame_t f{};
  if (httpd_ws_recv_frame(r, &f, 0) != ESP_OK || f.len > 4096) return ESP_FAIL;
  std::vector<uint8_t> b(f.len + 1);
  f.payload = b.data();
  if (f.len && httpd_ws_recv_frame(r, &f, f.len) != ESP_OK) return ESP_FAIL;
  if (f.type == HTTPD_WS_TYPE_TEXT) {
    std::lock_guard<std::mutex> l(mtx);
    inbox.push_back((char *)b.data());
  }
  return ESP_OK;
}

static void broadcast(void *) {  // tâche du serveur : état envoyé à tous les navigateurs connectés
  String s;
  {
    std::lock_guard<std::mutex> l(mtx);
    s = out;
  }
  int fds[CONFIG_LWIP_MAX_SOCKETS];
  size_t n = CONFIG_LWIP_MAX_SOCKETS;
  if (httpd_get_client_list(server, &n, fds) != ESP_OK) return;
  httpd_ws_frame_t f{};
  f.final = true;
  f.type = HTTPD_WS_TYPE_TEXT;
  f.payload = (uint8_t *)s.c_str();
  f.len = s.length();
  for (size_t i = 0; i < n; i++)
    if (httpd_ws_get_fd_info(server, fds[i]) == HTTPD_WS_CLIENT_WEBSOCKET) httpd_ws_send_frame_async(server, fds[i], &f);
}

#ifdef LCD_PINS
static esp_err_t screenBmp(httpd_req_t *r) {  // image de l'écran en BMP 16 bits (RGB565), lignes de haut en bas
  constexpr uint32_t W = 160, H = 80, N = W * H * 2;
  uint8_t h[66] = {'B', 'M'};
  auto put = [&](int at, uint32_t v) { memcpy(h + at, &v, 4); };
  put(2, sizeof h + N), put(10, sizeof h), put(14, 40), put(18, W), put(22, -H), put(26, 1 | 16 << 16), put(30, 3), put(34, N);
  put(54, 0xF800), put(58, 0x07E0), put(62, 0x001F);
  httpd_resp_set_type(r, "image/bmp");
  httpd_resp_send_chunk(r, (const char *)h, sizeof h);
  httpd_resp_send_chunk(r, (const char *)screenImage(), N);
  return httpd_resp_send_chunk(r, nullptr, 0);
}
#endif

void startWeb() {
  httpd_config_t c = HTTPD_DEFAULT_CONFIG();
  c.stack_size = 8192;
  c.max_open_sockets = 4;     // sockets partagés avec FTP, synchro, OTA
  c.lru_purge_enable = true;  // connexions les plus anciennes fermées si toutes sont prises
  httpd_start(&server, &c);
  auto on = [](const char *uri, esp_err_t (*h)(httpd_req_t *), bool ws = false) {
    httpd_uri_t u{};
    u.uri = uri;
    u.method = HTTP_GET;
    u.handler = h;
    u.is_websocket = ws;
    httpd_register_uri_handler(server, &u);
  };
  for (const char *p : {"/", "/reglage"}) on(p, pageGet);
  on("/ws", wsHandler, true);
#ifdef LCD_PINS
  on("/ecran.bmp", screenBmp);
#endif
}

void handleWeb() {
  std::vector<String> in;
  {
    std::lock_guard<std::mutex> l(mtx);
    in.swap(inbox);
  }
  for (auto &m : in) {
    JsonDocument d;
    if (!deserializeJson(d, m)) act(d);
  }
  static uint32_t last;
  if (in.empty() && !fresh && millis() - last < 300) return;  // état relu toutes les 0,3 s, et aussitôt après une action ou une connexion
  last = millis();
  String s = state();
  std::lock_guard<std::mutex> l(mtx);
  if (s == out && !fresh) return;
  out = s;
  fresh = false;
  httpd_queue_work(server, broadcast, nullptr);
}
