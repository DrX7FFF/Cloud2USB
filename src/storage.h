#pragma once

enum class Mode { USB, Network };

// Monte la SD et l'expose en clé USB lecture seule. Renvoie false si pas de SD.
bool startStorage();
bool cardOk();  // carte SD montée
void setMode(Mode m);
Mode mode();

// Serveur FTP (anonyme) sur la SD, actif uniquement en mode WiFi.
void handleFtp();
