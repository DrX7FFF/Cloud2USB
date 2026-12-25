#pragma once
#include <Arduino.h>
#include <IPAddress.h>

struct Settings {
  bool fixedIp;                             // IP statique (ip, mask, gw ; DNS = passerelle), sinon DHCP
  IPAddress ip, mask, gw;
  String email, since, site, dir, name;  // dir : dossier des nouvelles commandes emblibrary ; name : nom de l'appareil (box, <name>.local), vide = Cloud2USB-XXXXXX ; since : repère emblibrary (AAAA-MM-JJ ou date de la dernière commande) ; site : adresse emblibrary, vide = EMB_SITE
  String imap, mailUser, mailPass;  // boîte mail (serveur IMAP, adresse, mot de passe) recevant le code emblibrary, adresse vide = code saisi à la main
  uint16_t usbReturn;
  uint16_t screenOff;  // secondes sans appui en mode USB avant l'extinction du rétroéclairage
  bool flip;  // écran retourné (180°)  // minutes sans activité en mode WiFi avant le retour en mode USB, 0 = jamais
};

extern Settings settings;  // chargés au démarrage, modifiés directement puis enregistrés par saveSettings()

void loadSettings();
void saveSettings();
void clearSettings();  // efface tous les réglages
String deviceName();  // name s'il est valide, sinon Cloud2USB- + fin de l'adresse MAC
