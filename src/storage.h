#pragma once

// USB : clé USB ; Sync : carte à l'ESP32, synchro ; WiFi : carte à l'ESP32, FTP
enum class Mode { USB, Sync, WiFi };

// Monte la SD et l'expose en clé USB lecture seule. Renvoie false si pas de SD.
bool startStorage();
bool cardOk();  // carte SD montée
void setMode(Mode m);
Mode mode();

// Serveur FTP (anonyme) sur la SD, actif uniquement en mode WiFi (Mode::WiFi).
// Renvoie true s'il y a eu activité : changement d'état (connexion, liste d'un dossier, début ou fin de transfert) ou transfert en cours.
bool handleFtp();

#ifdef SD_NATIVE
#include <sd_protocol_types.h>
const sdmmc_card_t *cardInfo();  // informations de la carte SD (nullptr si pas de carte)
#endif
