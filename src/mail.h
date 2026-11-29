#pragma once
#include <Arduino.h>

// Boîte mail des réglages en IMAP (port 993, TLS). Échanges écrits dans log s'il est fourni.
uint32_t mailNext(Print *log);                  // numéro du prochain e-mail reçu, 0 si erreur
String mailCode(uint32_t from, Print *log);  // code de « NNNNNN is your code » reçu depuis from, ou ""

// Vérification de la connexion à la boîte, en tâche de fond
void mailCheckStart();
bool mailCheckRunning();
String mailCheckStatus();  // résultat de la dernière vérification
