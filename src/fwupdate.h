#pragma once
#include <Arduino.h>

// Mise à jour du programme depuis la dernière Release GitHub (firmware-<carte>.bin), en tâche de fond ; redémarrage si installée.
void fwUpdateStart(bool install);  // false : recherche seule, true : installation de la version trouvée
bool fwUpdateRunning();
String fwUpdateStatus();  // avancement, ou résultat de la dernière mise à jour
String fwUpdateFound();  // version trouvée, plus récente que celle installée ("" si aucune)
