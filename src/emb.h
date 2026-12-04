#pragma once
#include <Arduino.h>

// Téléchargement des achats emblibrary.com vers le dossier réglé (en mode WiFi), en tâche de fond.
extern const char *EMB_SITE;     // adresse du site par défaut
enum class EmbState { Idle, Running, WaitCode };

void embStart();                  // lance le téléchargement des commandes postérieures au repère
void embCode(const String &code); // code reçu par e-mail, quand embState() == WaitCode
EmbState embState();
String embStatus();               // journal d'avancement : étapes terminées puis étape en cours ou résultat
void embSetJournal(bool on);      // journal détaillé des échanges sur la SD (/_Cloud2USB_/journal.txt), non mémorisé
bool embJournal();
