#pragma once
#include <Arduino.h>

// Boîte Gmail en IMAP (mot de passe d'application). Échanges écrits dans log s'il est fourni.
uint32_t mailNext(const String &user, const String &pass, Print *log);                  // numéro du prochain e-mail reçu, 0 si erreur
String mailCode(const String &user, const String &pass, uint32_t from, Print *log);  // code de « NNNNNN is your code » reçu depuis from, ou ""
