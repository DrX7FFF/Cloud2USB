// Génère sur PC les images de l'écran (code de src/screen.cpp tel quel), dans images/
#include "screen.cpp"  // copie de src/screen.cpp faite par run.sh
#include <stdio.h>

WiFiClass WiFi;
Settings settings;
static Mode current = Mode::USB;
static String report;  // journal d'avancement de la synchro (ce que renvoie embStatus)
Mode mode() { return current; }
void setMode(Mode m) { current = m; }
String embStatus() { return report; }
EmbState embState() { return EmbState::Idle; }
void embStart() {}
bool sdTestRunning() { return false; }
uint32_t millis() { return 0; }
void pinMode(int, int) {}
void digitalWrite(int, int) {}
int digitalRead(int) { return 1; }

static void save(const char *name) {  // image 160×80 en PPM (RGB565 → RGB888)
  char path[128];
  snprintf(path, sizeof path, "images/%s.ppm", name);
  FILE *f = fopen(path, "wb");
  fprintf(f, "P6 %d %d 255\n", W, H);
  const uint16_t *p = canvas.getBuffer();
  for (int i = 0; i < W * H; i++) {
    uint8_t c[3] = {uint8_t((p[i] >> 11) * 255 / 31), uint8_t((p[i] >> 5 & 63) * 255 / 63), uint8_t((p[i] & 31) * 255 / 31)};
    fwrite(c, 1, 3, f);
  }
  fclose(f);
}

static void shot(const char *name, View v, int pg = 0, int lit = W) { view = v, page = pg, draw(lit), save(name); }
static void sync(const char *name, const String &line) {  // étape suivante de la synchro
  report += (report.length() ? "\n" : "") + line;
  shot(name, View::Sync);
}

int main() {
  u8.begin(canvas);
  shot("01_logo", View::Browse, 0);
  shot("02_info", View::Browse, 1);
  WiFi.mode = WIFI_AP;
  shot("03_info_point_acces", View::Browse, 1);
  WiFi.mode = WIFI_STA;
  shot("04_achats", View::Browse, 2);
  shot("05_achats_appui_long", View::Browse, 2, W / 2);
  shot("06_partage", View::Browse, 3);
  shot("07_partage_appui_long", View::Browse, 3, W / 2);
  shot("08_partage_actif", View::Folder);
  // Synchro : messages de src/emb.cpp, dans l'ordre d'une synchro avec connexion et 2 commandes
  sync("10_synchro_connexion", "Connexion...");
  sync("11_synchro_connexion_site", "Connexion au site...");
  sync("12_synchro_code_envoye", "Code envoyé à prenom.nom@gmx.fr");
  sync("13_synchro_verification_code", "Vérification du code...");
  sync("14_synchro_liste", "Liste des commandes...");
  sync("15_synchro_motif", "2026 12 20 00 - 1/3 - Sunflower Wreath Applique");
  sync("15b_synchro_motif_long", "2026 12 31 00 - 16/20 - Christmas Holly Berries Border Corner Applique Design");
  sync("15c_synchro_motif_long_ko", "2026 11 11 00 - 1/6 - Delft Blue Snowman - All Sizes - 2708 ko");
  sync("16_synchro_motif_ko", "2026 12 20 00 - 2/3 - Christmas Gnome - 2345 ko");
  sync("17_synchro_commande_finie", "9 fichiers .jef");
  sync("18_synchro_motif_2", "2026 12 20 01 - 1/1 - Gift Card");
  sync("19_synchro_a_la_main", "0 fichier .jef\n  à télécharger à la main : Gift Card [carte cadeau]");
  report += "\nSynchro terminée.";
  shot("20_resume", View::Summary);
  report = "Connexion...\nListe des commandes...\nAucune nouvelle commande.\nSynchro terminée.";
  shot("21_resume_aucune", View::Summary);
  report = "Connexion...\nConnexion au site...\nErreur : page de connexion inattendue";
  shot("22_resume_erreur", View::Summary);
}
