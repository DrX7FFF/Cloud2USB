#ifdef LCD_PINS
#include "screen.h"
#include <Arduino.h>
#include <WiFi.h>
#include <Adafruit_GFX.h>
#include <U8g2_for_Adafruit_GFX.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include "esp_lcd_st7735.h"
#include "storage.h"
#include "emb.h"
#include "sdtest.h"
#include "settings.h"
#include "modes.h"

static constexpr int W = 160, H = 80, TXT_X = 46, TXT_W = W - TXT_X - 1;  // TXT_X, TXT_W : début et largeur du texte à droite de l'icône
static constexpr int PIN[] = {LCD_PINS};
static gpio_num_t pin(int i) { return gpio_num_t(PIN[i]); }  // MOSI, CLK, CS, DC, RST, rétroéclairage (allumé à l'état bas)
static constexpr uint32_t PINK = 0xF03C78, CYAN = 0x00BED2, TEAL = 0x00A096,
  VIOLET = 0x5A50DC, GREEN = 0x149646, LIME = 0x8CC828, RED = 0xC81E1E, CORAL = 0xF05A3C;
static GFXcanvas16 canvas(W, H);
static U8G2_FOR_ADAFRUIT_GFX u8;
static esp_lcd_panel_handle_t panel;
static uint16_t *tx;  // image envoyée à l'écran (octets inversés)

enum class View { Browse, Sync, Summary, Folder };
static View view;
static int page;  // écran parcouru : 0 Logo, 1 Info, 2 Synchro, 3 Dossier
static uint32_t lastAction, pressStart;
static String shown;  // contenu affiché, redessiné quand il change
static bool pressed, used, on = true;  // on : rétroéclairage allumé  // used : appui de 3 s déjà pris en compte, attente du relâchement

static void font(const uint8_t *f) {  // setFont remet le texte avec fond : texte sans fond rétabli
  u8.setFont(f);
  u8.setFontMode(1);
}

static uint16_t rgb(uint32_t c) { return (c >> 8 & 0xF800) | (c >> 5 & 0x07E0) | (c >> 3 & 0x1F); }  // 0xRRGGBB → RGB565
static uint32_t mix(uint32_t a, uint32_t b, int t) {  // t de 0 à 255
  uint32_t r = 0;
  for (int s = 0; s < 24; s += 8) r |= (((a >> s & 255) * (255 - t) + (b >> s & 255) * t) / 255) << s;
  return r;
}
static uint32_t dim(uint32_t c) { return c >> 2 & 0x3F3F3F; }
static uint32_t light(uint32_t c) { return mix(c, 0xFFFFFF, 40); }

// Dégradé diagonal ; à droite de lit, assombri (remplissage de l'appui long)
static void background(uint32_t c1, uint32_t c2, int lit) {
  for (int x = 0; x < W; x++)
    for (int y = 0; y < H; y++) {
      uint32_t c = mix(c1, c2, x * 179 / W + y * 76 / H);
      canvas.drawPixel(x, y, rgb(x < lit ? c : dim(c)));
    }
}

static void dots(int n, uint32_t c2) {  // rang de l'écran parcouru
  for (int i = 0; i < 4; i++) canvas.fillCircle(W / 2 - 18 + i * 12, H - 5, 2, i == n ? 0xFFFF : rgb(mix(c2, 0xFFFFFF, 90)));
}

static void icon(char kind, uint32_t c1) {
  const int x = 22, y = 40;
  uint16_t w = 0xFFFF, bg = rgb(light(c1));
  canvas.fillCircle(x, y, 18, bg);
  switch (kind) {
    case 'i':  // information
      canvas.fillCircle(x, y, 13, w);
      canvas.fillCircle(x, y, 10, bg);
      canvas.fillCircle(x, y - 6, 2, w);
      canvas.fillRect(x - 2, y - 2, 5, 9, w);
      break;
    case 's':  // synchro : anneau coupé à gauche et à droite, flèches
      canvas.fillCircle(x, y, 12, w);
      canvas.fillCircle(x, y, 9, bg);
      canvas.fillRect(x + 6, y - 3, 8, 7, bg);
      canvas.fillRect(x - 13, y - 3, 8, 7, bg);
      canvas.fillTriangle(x + 5, y - 5, x + 15, y - 5, x + 10, y + 2, w);
      canvas.fillTriangle(x - 15, y + 5, x - 5, y + 5, x - 10, y - 2, w);
      break;
    case 'd':  // dossier
      canvas.fillRoundRect(x - 14, y - 9, 12, 6, 2, w);
      canvas.fillRoundRect(x - 14, y - 6, 28, 18, 3, w);
      break;
    case 'v':  // terminé
      canvas.fillCircle(x, y, 13, w);
      for (int d = -2; d <= 1; d++) {
        canvas.drawLine(x - 6, y + d, x - 2, y + 5 + d, rgb(GREEN));
        canvas.drawLine(x - 2, y + 5 + d, x + 7, y - 6 + d, rgb(GREEN));
      }
      break;
  }
}

// Texte coupé aux espaces en lignes de largeur max (la dernière tronquée)
static std::vector<String> wrap(String s, int max, size_t n) {
  std::vector<String> r;
  s.trim();
  while (s.length() && r.size() < n) {
    int cut = s.length();
    while (u8.getUTF8Width(s.substring(0, cut).c_str()) > max) {
      int sp = s.lastIndexOf(' ', cut - 1);
      cut = sp > 0 && r.size() + 1 < n ? sp : cut - 1;
    }
    r.push_back(s.substring(0, cut));
    s = s.substring(cut);
    s.trim();
  }
  return r;
}

// kind 0 : sans icône, texte depuis le bord gauche
static void card(uint32_t c1, uint32_t c2, char kind, const String &title, std::vector<String> lines, int lit = W, int n = -1) {
  background(c1, c2, lit);
  int x = kind ? TXT_X : 4;
  if (kind) icon(kind, c1);
  font(u8g2_font_helvB18_tf);
  int y = lines.empty() ? 49 : 28;
  u8.drawUTF8(x, y, title.c_str());
  font(u8g2_font_helvR10_tf);
  y += 3;
  for (auto &l : lines) u8.drawUTF8(x, y += 13, l.c_str());
  if (n >= 0) dots(n, c2);
}

static void logo() {
  background(0xFF5E62, 0x823CDC, W);
  for (auto c : {std::array<int, 3>{20, 14, 18}, {145, 70, 24}, {140, 8, 8}}) canvas.fillCircle(c[0], c[1], c[2], rgb(0xFF96A0));
  font(u8g2_font_helvB24_tf);
  int x = (W - u8.getUTF8Width("Momoky")) / 2;
  u8.setForegroundColor(rgb(0x50145A));
  u8.drawUTF8(x + 2, 49, "Momoky");
  u8.setForegroundColor(0xFFFF);
  u8.drawUTF8(x, 47, "Momoky");
  dots(0, 0x823CDC);
}

static void info(const String &host) {  // nom complet et adresse IP, centrés, sur le dégradé du logo (sans les bulles)
  background(0xFF5E62, 0x823CDC, W);
  font(u8g2_font_luRS12_tf);
  String l[] = {host + ".local", (WiFi.getMode() == WIFI_AP ? WiFi.softAPIP() : WiFi.localIP()).toString()};
  for (int i = 0; i < 2; i++) u8.drawUTF8((W - u8.getUTF8Width(l[i].c_str())) / 2, 32 + i * 20, l[i].c_str());
  dots(1, 0x823CDC);
}

static String lastLine(const String &s) { return s.substring(s.lastIndexOf('\n') + 1); }

// Étape de la synchro ; téléchargement d'un motif (« <dossier> - i/n - <nom>[ - <n> ko] ») sans titre :
// dossier à gauche et i/n à droite, nom sur 2 lignes, Ko à droite
static void syncStep() {
  String l = lastLine(embStatus());
  int a = l.indexOf(" - "), b = l.indexOf(" - ", a + 3), k = l.lastIndexOf('-');
  String count = l.substring(a + 3, b), name = l.substring(b + 3), ko;
  font(u8g2_font_helvR10_tf);
  if (a < 0 || b < 0 || count.indexOf('/') < 0) return card(modeColor(Mode::Sync), CYAN, 0, modeName(Mode::Sync), wrap(l, W - 8, 3));
  background(modeColor(Mode::Sync), CYAN, W);
  if (k > b && l.endsWith(" ko")) ko = l.substring(k + 2), name = l.substring(b + 3, k - 1);
  auto right = [](const String &t, int y) { u8.drawUTF8(W - 4 - u8.getUTF8Width(t.c_str()), y, t.c_str()); };
  int y = 17;
  u8.drawUTF8(4, y, l.substring(0, a).c_str());
  right(count, y);
  for (auto &n : wrap(name, W - 8, 2)) u8.drawUTF8(4, y += 17, n.c_str());
  if (ko.length()) right(ko, y + 17);
}

static void summary() {
  String st = embStatus();
  if (lastLine(st).startsWith("Erreur")) return card(RED, CORAL, 'i', "Erreur", wrap(lastLine(st).substring(9), TXT_W, 3));
  int dirs = 0, manual = 0;
  for (int i = st.indexOf(" .jef"); i >= 0; i = st.indexOf(" .jef", i + 1)) dirs++;
  for (int i = st.indexOf("à la main"); i >= 0; i = st.indexOf("à la main", i + 1)) manual++;
  std::vector<String> l;
  if (!dirs) l = wrap("Aucune nouvelle commande", TXT_W, 2);
  else l.push_back(String(dirs) + (dirs > 1 ? " dossiers créés" : " dossier créé"));
  if (manual) l.push_back(String(manual) + (manual > 1 ? " motifs à la main" : " motif à la main"));
  card(GREEN, LIME, 'v', "Terminé", l);
}

static void draw(int lit) {
  String host = WiFi.getHostname();
  switch (view) {
    case View::Browse:
      if (page == 0) logo();
      if (page == 1) info(host);
      if (page == 2) card(modeColor(Mode::Sync), CYAN, 's', String(modeName(Mode::Sync)) + "...", {}, lit, 2);
      if (page == 3) card(modeColor(Mode::WiFi), PINK, 'd', String(modeName(Mode::WiFi)) + "...", {}, lit, 3);
      break;
    case View::Sync: syncStep(); break;
    case View::Summary: summary(); break;
    case View::Folder: card(modeColor(Mode::WiFi), PINK, 'd', "Partagé", {}, lit); break;
  }
  const uint16_t *p = canvas.getBuffer();
  for (int i = 0; i < W * H; i++) tx[i] = p[i] << 8 | p[i] >> 8;  // l'écran attend l'octet fort en premier
  esp_lcd_panel_draw_bitmap(panel, 0, 0, W, H, tx);
}

static void backlight(bool b) {
  on = b;
  digitalWrite(pin(5), !b);  // allumé à l'état bas
}

static void longPress() {  // bouton maintenu 3 s ; l'écran suit ensuite le mode (handleScreen)
  if (sdTestRunning()) return;
  if (view == View::Folder) setMode(Mode::USB);
  else if (mode() == Mode::USB) setMode(page == 2 ? Mode::Sync : Mode::WiFi);
}

void handleScreen() {
  static uint32_t tick;
  uint32_t now = millis();
  if (now - tick < 30) return;
  tick = now;
  bool down = !digitalRead(BTN_PIN), filling = view == View::Folder || (view == View::Browse && (page == 2 || page == 3));
  static Mode last = mode();
  if (mode() != last) last = mode(), lastAction = now, backlight(true);
  if (down && !pressed) {
    pressed = true, pressStart = now;
    if (!on) used = true, backlight(true);  // écran éteint : l'appui ne fait que rallumer
  }
  uint32_t held = pressed && !used ? now - pressStart : 0;
  if (pressed && !down) {  // relâché
    pressed = false, lastAction = now;
    if (used) used = false;
    else if (view == View::Summary) view = View::Browse, page = 0;
    else if (view == View::Browse && held < 500) page = (page + 1) % 4;  // appui court ; plus long : remplissage abandonné
    held = 0;
  }
  if (filling && held >= 3000) used = true, held = 0, longPress();
  // écran du mode, quel que soit le déclencheur (bouton, page web, retour automatique)
  if (mode() == Mode::Sync) view = View::Sync;
  else if (view == View::Sync) view = View::Summary;
  if (mode() == Mode::WiFi) view = View::Folder;
  else if (view == View::Folder) view = View::Browse, page = 0;
  if (view == View::Browse && page && !pressed && now - lastAction >= 20000) page = 0;
  if (on && mode() == Mode::USB && !pressed && now - lastAction >= settings.screenOff * 1000u) backlight(false);
  int lit = filling && pressed && !used ? W * held / 3000 : W;
  String key = String(int(view)) + page + "|" + lit + "|" + WiFi.localIP().toString() + (view == View::Sync || view == View::Summary ? embStatus() : "");
  if (key != shown) shown = key, draw(lit);
}

void startScreen() {
  pinMode(BTN_PIN, INPUT_PULLUP);
  pinMode(pin(5), OUTPUT);
  digitalWrite(pin(5), LOW);  // rétroéclairage allumé
  spi_bus_config_t bus = ST7735_PANEL_BUS_SPI_CONFIG(pin(1), pin(0), W * H * 2);
  spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO);
  esp_lcd_panel_io_spi_config_t ioc = ST7735_PANEL_IO_SPI_CONFIG(pin(2), pin(3), nullptr, nullptr);
  esp_lcd_panel_io_handle_t io;
  esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &ioc, &io);
  esp_lcd_panel_dev_config_t pc{};
  pc.reset_gpio_num = pin(4);
  pc.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR;
  pc.bits_per_pixel = 16;
  esp_lcd_new_panel_st7735(io, &pc, &panel);
  esp_lcd_panel_reset(panel);
  esp_lcd_panel_init(panel);
  esp_lcd_panel_invert_color(panel, true);
  esp_lcd_panel_set_gap(panel, 1, 26);  // réglages de l'exemple LilyGO, écran à l'horizontale
  esp_lcd_panel_swap_xy(panel, true);
  screenOrientation();
  esp_lcd_panel_disp_on_off(panel, true);
  tx = (uint16_t *)heap_caps_malloc(W * H * 2, MALLOC_CAP_DMA);
  u8.begin(canvas);
  u8.setForegroundColor(0xFFFF);
  handleScreen();
}

void screenOrientation() {
  esp_lcd_panel_mirror(panel, settings.flip, !settings.flip);
  shown = "";
}

const uint16_t *screenImage() { return canvas.getBuffer(); }
#endif
