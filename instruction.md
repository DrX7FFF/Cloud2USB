# Cloud2USB — Instructions pour Claude Code

## Objectif
Un ESP32 branché sur le port USB d'une brodeuse se présente comme une clé USB (mass storage, en lecture/écriture pour le proto ; règles à affiner).
Les fichiers de broderie sont déposés en FTP ou téléchargés depuis emblibrary.com ; la brodeuse les voit sur la "clé".

## Architecture retenue
- Carte SD = stockage local.
- Trois modes (page web, bouton de l'écran), noms et couleurs définis à un seul endroit (`modes.h`) :
  1. **USB** (par défaut) : la SD est exposée en clé USB (mass storage, MSC) à la brodeuse ; en lecture/écriture pour l'appareil branché (brodeuse ou PC) ; FTP coupé ; aucune écriture par l'ESP32 lui-même.
  2. **Synchro** (nommé « Achats » pour l'utilisateur depuis le 2026-12-25) : USB détaché, SD relue, synchro emblibrary lancée aussitôt, FTP coupé ; retour automatique en USB à la fin ; changement de mode bloqué pendant la synchro.
  3. **WiFi** (nommé « Partage » pour l'utilisateur depuis le 2026-12-25) : USB détaché (la brodeuse voit la clé débranchée, le câble reste branché pour l'alimentation), SD relue (remontée) au passage dans ce mode puis en lecture/écriture par l'ESP32, exposée en FTP.
- Règle absolue : jamais d'écriture sur la SD par l'ESP32 pendant qu'elle est exposée en USB.
- Un seul maître à la fois sur la SD (USB ou FTP) : ni lecture seule USB pendant le FTP, ni FTP en lecture seule pendant l'USB pour le POC (cache de l'appareil branché, écritures différées du PC, bibliothèque FTP sans lecture seule).
- Page web servie par l'ESP32, en onglets (une adresse par onglet) : Accueil (trois boutons de mode, adresse FTP en mode WiFi, avancement de la synchro et saisie du code), Réglage (EmbLibrary : e-mail, adresse du site, « Depuis » ; E-mail : serveur IMAP, boîte, mot de passe, bouton « Vérifier » la connexion en tâche de fond ; Expert : journal détaillé, test de la carte SD : écriture puis relecture de 8 Mo en tâche de fond, en mode WiFi, avancement et débits affichés ; WiFi, regroupé dans Réglage le 2026-12-23 : adresse MAC ; nom de l'appareil (vide ou invalide = Cloud2USB-XXXXXX, fin de l'adresse MAC) : nom vu par la box et adresse <nom>.local (page, FTP, OTA), pour plusieurs appareils sur le même réseau ; le point d'accès reste « Cloud2USB », il ne sert qu'à la première configuration, un appareil à la fois ; nom du réseau, mot de passe, DHCP ou IP statique : IP, masque, passerelle servant aussi de DNS ; valeurs en cours toujours affichées, champs grisés en DHCP ; IP statique invalide → DHCP) (page maison : serveur web d'ESP-IDF `esp_http_server` + Preferences, pas de WiFiManager). Sans Wi-Fi configuré ou joignable : point d'accès « Cloud2USB » ; sinon connexion à la box, page toujours accessible (<nom>.local).
- Dossier `_Cloud2USB_/` à la racine de la SD réservé à l'appareil (`tmp.zip`, `journal.txt`, `test.bin`).
- Accès réseau aux fichiers : FTP (plutôt que WebDAV), pour organiser dossiers et fichiers et renommer depuis Android (« Gestionnaire de fichiers + »), Nautilus ou l'explorateur Windows.
- POC : au plus simple et au plus fiable. Framework Arduino. FTP = `xreef/SimpleFTPServer` (anonyme, port 21), actif uniquement en mode WiFi. Page web : `esp_http_server` (composant d'ESP-IDF fourni compilé avec le cœur Arduino, WebSocket activé), port 80, une seule page (onglets côté navigateur, adresses / et /reglage) ; état complet envoyé en JSON par le WebSocket `/ws` à chaque changement (relu toutes les 0,3 s), actions envoyées par la page en JSON et traitées dans la boucle principale ; champ réécrit seulement quand la valeur de l'appareil change (saisie en cours gardée) ; reconnexion automatique. (WebDAV abandonné : ESPWebDAV ne compile pas sur S2 / Arduino 3, `zonque/webdav-server` sans verrouillage et non maintenue.)
- Clé USB : classe Arduino `USBMSC`, lecture/écriture (`isWritable(true)`) ; mode WiFi = `tud_disconnect()`, retour USB = `tud_connect()`. Mode USB au démarrage. Au démarrage, on attend que l'appareil branché ait reconnu la clé (événement USB « démarré », 5 s max pour le cas d'un simple chargeur) avant de lancer Wi-Fi, web, FTP et OTA : la reconnaissance se fait sans concurrence. (La tâche USB a déjà la priorité la plus haute ; l'événement d'éjection est ignoré car la brodeuse ne l'envoie peut-être pas.)
- Partitions : T8 `min_spiffs.csv` (2 × 1,9 Mo pour le programme ; SPIFFS 128 Ko non utilisé) ; XIAO `default_8MB.csv` (par défaut de la carte) ; T-Dongle `default_16MB.csv`.
- OTA : ArduinoOTA depuis PlatformIO (`pio run -e ota -t upload`, cible <nom>.local, à reporter dans platformio.ini).
- Mise à jour du firmware depuis la page web (bouton « Mise à jour du firmware » dans Réglage, mode WiFi) : programme compilé par GitHub Actions et publié en Release pour chaque carte à chaque version marquée (dépôt public DrX7FFF/Cloud2USB), téléchargé par l'ESP32 depuis la dernière Release puis écrit dans la seconde partition et redémarrage ; versions comparées avant.
- Heure : NTP (`pool.ntp.org`, heure de Paris), affichée dans Réglage (sans heure, les fichiers écrits en FTP sont datés du 1er janvier).
- Téléchargement des achats emblibrary.com (étude validée sur PC le 2026-11-26, détail dans `docs/emblibrary/`), en mode WiFi, réglages sur la page web :
  - Connexion : e-mail puis code à 6 chiffres reçu, une seule fois ; la session est ensuite réutilisée (durée réelle de validité non mesurée). Ne pas multiplier les demandes de code (blocage constaté après 4 demandes en ~20 min).
  - Code lu automatiquement en IMAP (port 993, TLS) dans la boîte réglée, chez n'importe quel fournisseur (ex. GMX : `imap.gmx.net`) ; l'IMAP doit y être activé. Boîte vide = code saisi à la main.
  - Un dossier par commande dans le dossier réglé (défaut `/EMB/Embf/_Nouveau_`), nommé `AAAA MM JJ NN` (jour de la commande, heure de Paris ; NN = rang de la commande dans le jour, 00 pour la première).
  - Déjà téléchargé = repère sauvegardé (date de la dernière commande traitée), pas les fichiers présents (tri et effacement libres). Premier lancement : date de départ saisie.
  - Par motif : tous les `.jef` du ZIP (un par taille pour « All Sizes ») + l'image du motif (`<sku>.jpg`).
  - Motif en échec (carte cadeau, erreur) : signalé « à télécharger à la main », ignoré ; le repère avance quand même.
  - ESP32 : ZIP (4,5 Mo et plus constatés pour « All Sizes ») reçu au fil de l'eau dans `_Cloud2USB_/tmp.zip` sur la SD (pas de limite de taille liée à la mémoire), puis sommaire lu à la fin du fichier, chaque `.jef` chargé seul en mémoire, décompressé avec le décompresseur intégré à la puce (ROM) et écrit ; ZIP temporaire effacé.
  - Mise en œuvre (`emb.cpp`) : tâche de fond ; adresse du site réglable (vide = `https://account.emblibrary.com`) ; à chaque exécution, identifiants de l'extension de téléchargement (`appId`, `configurationRecordId`, `registrationUuid` = `extension.id`), adresse (`url_domain`) et boutique (`shop_name`) lus dans la page `/orders` (balise `extensions-data`, objet `order-oneclick-download`), car ils changent avec les versions de l'appli ; absents → arrêt « page des commandes inattendue » ; certificat du site non vérifié (POC) ; e-mail et repère « Depuis » mémorisés dans les réglages, le repère avance après chaque commande ; cookies de session gardés en mémoire de réglages.
  - Page web : mode Synchro ; si le site n'accepte plus la session, l'e-mail est envoyé et la page affiche le champ code + « Valider » (10 min max) ; avancement affiché en direct (WebSocket) ; changement de mode bloqué pendant la synchro ; compte rendu (dossiers créés, motifs à télécharger à la main).
  - Journal détaillé des échanges (envoyé / reçu) : activable depuis la page web, non mémorisé (désactivé au démarrage), écrit dans `_Cloud2USB_/journal.txt` sur la SD, refait à chaque téléchargement ; lisible en FTP. Contient e-mail, code et cookies.
- Écran : affiche l'état de l'appareil (seule source d'information : le port USB est pris par la brodeuse, pas de journal série).

## Matériel : Seeed XIAO ESP32S3 (environnements `xiaos3`, `xiaos3_ota`), carte retenue
- ESP32-S3R8 : 512 Ko SRAM, PSRAM 8 Mo, flash 8 Mo, double cœur. Antenne externe U.FL.
- USB-C relié directement à l'USB natif (GPIO19/20). Réglé en clé USB (TinyUSB), pas en port série : flash par câble en maintenant BOOT au branchement, sinon OTA.
- Carte SD en natif 4 lignes (SD_MMC), module LC Studio (SD pleine taille) : CLK = D9 (GPIO8, broche SCK du module), CMD = D8 (GPIO7, MOSI), DAT0 = D10 (GPIO9, MISO), DAT1 = D1 (GPIO2, patte 8 du support), DAT2 = D2 (GPIO3, patte 9 du support), DAT3 = D7 (GPIO44, CS) ; module alimenté en 3V3. Module modifié : piste reliant les pattes 8 et 9 coupée, résistances de tirage 10 kΩ vers 3,3 V ajoutées sur DAT2 et DAT3 (d'origine sur CLK, CMD, DAT0, DAT1).
- Choix du S3 : sur le T8 S2, la SD en SPI n'est pas viable avec le Wi-Fi connecté, même sans aucun trafic : écritures arrêtées avant la fin (9 fichiers sur 20 ; 0 sur 20 sans Wi-Fi ; données écrites justes), tests du 2026-11-27 avec `testsd/` (`./run.sh <étape> <nom>`). À refaire sur la XIAO. Mémoire interne du S2 trop juste aussi pour la connexion chiffrée.
- LED orange intégrée sur GPIO21 (allumée à l'état bas).

## Matériel : LilyGO T-Dongle-S3-Plus (environnements `tdongle`, `tdongle_ota`), format clé, écran
- Documentation : https://github.com/Xinyuan-LilyGO/T-Dongle-S3/blob/main/docs/en/t-dongle-s3-plus/REAMDE.MD (broches, écran ST7735 160×80 0,96", bouton GPIO0) ; exemples : https://github.com/Xinyuan-LilyGO/T-Dongle-S3 (dossier `examples/`).
- ESP32-S3, flash 16 Mo (QIO), PSRAM 8 Mo (OPI), double cœur (définition `boards/dongles3-plus.json` du dépôt `Xinyuan-LilyGO/T-Dongle-S3`, carte PlatformIO `esp32-s3-devkitc-1` + `qio_opi`).
- Connecteur USB relié directement à l'USB natif, réglé en clé USB (TinyUSB) comme la XIAO.
- Carte SD en natif 4 lignes (exemple `sd_card.ino` LilyGO) : CLK GPIO12, CMD GPIO16, D0 GPIO14, D1 GPIO17, D2 GPIO21, D3 GPIO18.
- LED APA102 : données GPIO40, horloge GPIO39 (exemple `usb_mass_storage_led.ino`).
- Broches SD et LED en options de compilation (`SD_PINS`, `LED_PIN`, `LED_CLK`), même programme pour toutes les cartes.
- Écran + bouton (évolution à venir) : chaque appui court sur le bouton passe à l'écran suivant :
  1. Logo « Momoky » seul.
  2. Info : nom pour l'utilisation FTP ou HTTP, et adresse IP.
  3. Synchro ...
  4. Dossier ...
  Écran 1 après le démarrage ; retour à l'écran 1 après 20 s sans appui ; après l'écran 4, retour à l'écran 1.
  Écrans Synchro et Dossier, bouton maintenu : le fond se remplit de gauche à droite pendant 3 s (5 s jusqu'au 2026-12-25). Relâché avant la fin : le remplissage repart de 0 et les 20 s repartent. Maintenu 3 s : la fonction de l'écran se lance :
  - Synchro : passage en mode WiFi puis téléchargement des nouveaux achats ; les étapes en cours s'affichent à l'écran.
  - Dossier : passage en mode WiFi ; l'écran « Mode Dossier » reste affiché jusqu'à la désactivation (à affiner à l'utilisation).
  Chaque écran est une image en mémoire, servie telle quelle à la page web.

## Matériel : LilyGO T8 ESP32-S2 (V1.1, écran ST7789 1.14"), environnements `t8s2`, `ota`
- ESP32-S2, 4 Mo flash, PSRAM 8 Mo, mono-cœur.
- USB OTG natif sur GPIO19 (D-) / GPIO20 (D+) : mettre les interrupteurs DIP côté USB-C en position OTG (par défaut reliés au convertisseur USB-série).
- Carte SD (SPI, pas de SDMMC sur le S2) : CS 10, MOSI 11, SCLK 12, MISO 13.
- Écran ST7789 135×240 : CS 34, MOSI 35, SCLK 36, DC 37, RST 38, BL 33.
- Référence de config PlatformIO fonctionnelle (écran) : dépôt `DrX7FFF/ESP32LilygoScreen` (`board = esp32-s2-saola-1`, framework arduino, TFT_eSPI).

## Brodeuse : Elna eXpressive 830 (équivalent Janome MC500E / elna 830E)
- Fichiers lus : `.jef` uniquement.
- Système de fichiers : FAT32.
- Taille max du support : 16 Go → carte SD ≤ 16 Go, ou partition exposée ≤ 16 Go.
- Emplacement : `EMB/Embf/` créé par la machine ; `.jef` lus dans `Embf` ou à la racine ; dossiers perso dans `EMB` (notice Janome MC500E/400E).

## Contraintes
- USB Full Speed : ~1 Mo/s max.
- Pilote SPI de la SD (cœur Arduino, T8) : il range les données par mots de 4 octets ; une lecture en milieu de fichier vers une adresse non multiple de 4 fait planter la puce (LoadStoreAlignment, constaté le 2026-11-26). Lectures à position quelconque : depuis un début de secteur, par secteurs de 512 o, via un tampon aligné.
- Le basculement WiFi → USB ne doit pas intervenir pendant une lecture de la brodeuse.

## Acquis (ne pas régresser)
- Versions éprouvées : plateforme `espressif32@9.0.0`, cœur Arduino 4.0.0 (Release v0.2.5 du 2026-12-04 compilée par GitHub Actions, installée sur la XIAO depuis la page web).
- Journal de debug du cœur : `-DCORE_DEBUG_LEVEL=2` ne suffit pas, la plateforme ajoute `-DCORE_DEBUG_LEVEL=0` après nos options → `build_unflags = -DCORE_DEBUG_LEVEL=0`.

### Validé sur la carte (2026-12-24)
- Page web en WebSocket (demande du 2026-12-23 ; validé sur la carte le 2026-12-24) : l'utilisation actuelle n'est pas confortable. Toutes les pages et toutes les interactions passent par le WebSocket, affichage actualisé directement ; la mémoire de la carte le permet, viser l'ergonomie.
- Modes homogénéisés (décisions du 2026-12-23 ; programmé le 2026-12-23 : modes, page d'accueil, écran, couleur de la LED APA102 ; validé sur la carte le 2026-12-24 ; cadre de couleur de l'écran abandonné le 2026-12-24) : trois modes d'utilisation, simples, pas techniques ; noms définis à un seul endroit du programme (faciles à renommer) ; « Synchro » remplace « Téléchargement » partout pour l'utilisateur ; « Mode Dossier » abandonné.
  1. **USB** : se comporte comme une clé USB (brodeuse ou PC ; « Broderie » écarté, trompeur sur un PC).
  2. **Synchro** : lance automatiquement toute la synchronisation (nouveaux achats) ; FTP coupé ; code demandé : attente 10 min max comme aujourd'hui ; à la fin (ou après l'attente), retour automatique en USB ; changement de mode bloqué tant que la synchro tourne.
  3. **WiFi** : USB détaché, accès aux fichiers en FTP ; retour automatique en USB après X minutes sans activité (seulement ce mode) ; test de la carte SD et mise à jour du firmware seulement dans ce mode.
  - Écran T-Dongle : l'écran « Synchro » = mode Synchro, l'écran « Dossier » = mode WiFi. Nom du mode affiché en gros (d'où « USB » plutôt que « Clé USB »).
  - Une couleur par mode, la même partout (écran, LED, page web) : vert USB, bleu Synchro, orange WiFi.
  - Page d'accueil : trois gros boutons, mode actif en surbrillance, sans texte sous les boutons ; ni image de l'écran ni « Choisir le mode : » (retirés le 2026-12-23).
  - Synchro : une ligne d'étape à la fois en langage courant (« connexion au site », « commande 2/3 », « terminé : 6 motifs »).

### Validé sur la carte (2026-12-26)
- Écran T-Dongle (programmé du 2026-12-24 au 2026-12-26) ; images générées sur PC avec le code de l'écran tel quel : `testecran/run.sh` → `testecran/images/` (messages de la synchro simulés, nom et IP inventés) :
  - Écrans parcourus : titres « Achats... », « Partage... », « Partagé » (mode actif, sans texte dessous) ; « Appui long » retiré ; appui long de 3 s ; icônes réduites (diamètre 36 au lieu de 44) ; titres en helvB18 (police de secours helvB14 retirée, tous les titres tiennent : Partage... 112 px pour 113) ; texte dessous en helvR10.
  - Écran Info : sans titre ni icône, dégradé du logo sans les bulles (bulles sur l'écran d'accueil seulement) ; <nom>.local et adresse IP centrés, en Lucida luRS12 fixe (choisie après essai de 6 polices sur la carte) ; le nom par défaut Cloud2USB-XXXXXX.local (205 px) dépasse les 160 px de l'écran : à juger.
  - Achats en cours : sans icône, texte depuis le bord gauche, titre « Achats » + étape sur 3 lignes ; téléchargement d'un motif sans titre : dossier à gauche et i/n à droite, nom sur 2 lignes (coupé au-delà), taille en ko à droite.
  - Traces noires autour du texte : la bibliothèque de texte remet le fond à chaque changement de police ; texte sans fond rétabli après chaque changement.
  - Extinction (le T-Dongle chauffe, constaté le 2026-12-21, rétroéclairage toujours à fond) : délai réglable en secondes (Réglage > Écran, 30 par défaut) ; en mode USB, rétroéclairage éteint au bout du délai ; rallumé à chaque changement de mode ; écran éteint : un appui ne fait que rallumer.
  - Changement de mode depuis la page web ou retour automatique en USB : l'écran suit le mode quel que soit le déclencheur (déjà programmé).
- Messages de la synchro (2026-12-26, page web et écran) : motif `<dossier> - i/n - <nom> - <n> ko` (ex. `2026 11 11 00 - 1/6 - Delft Blue Snowman - All Sizes - 2708 ko`) ; fin de commande `8 fichiers .jef` (`1 fichier .jef`) ; « ko » au lieu de « Ko » partout ; trois points et tiret normal au lieu de « … » et « — » (polices de l'écran limitées aux caractères d'Europe de l'Ouest ; les noms de motifs venus du site ne sont pas filtrés).

## Points ouverts
- Page emblibrary : après « Valider » le code, la page restait sur la saisie ; normalement réglé par le WebSocket (2026-12-23), à vérifier (tests prévus plus tard).
- Cloudflare (2026-12-21, journal) : soir de plusieurs tentatives, réponses 429 « Verifying your connection... » (`Cf-Mitigated: challenge`, vérification faite par un navigateur, impossible pour l'ESP32), une fois sur la page de connexion (22:58 heure de Paris), une fois sur l'envoi du code (23:39) alors que le code lu en IMAP était le bon. Le message affiché (« page de connexion inattendue », « code refusé ») ne dit pas que c'est un blocage. À revoir : message dédié pour la réponse 429 ; si le blocage revient sans tentatives rapprochées, revoir la façon de se connecter. Le 2026-12-22 (nuit), depuis le navigateur du PC en fenêtre privée : e-mail saisi, aucun code reçu (blocage aussi côté navigateur, même adresse internet ou même compte). Captures du navigateur (HAR, fenêtre privée, 2026-12-22 00:05 et 00:17, `docs/emblibrary/HAR*/`, hors dépôt) : le navigateur passe par « Login with Shop » (fenêtre Shop intégrée) et jamais par `account.emblibrary.com/authentication/login` (chemin de l'ESP) ; détour `emblibrary.com/services/login_with_shop/buyer/start` (→ `shop.app/accounts/bounce` → `buyer/complete`) avant la page de connexion, absent côté ESP ; e-mail envoyé à `shop.app/accounts/authentication/graphql` (`EmailInputNextStepMutation`) : 1re réponse `EMAIL_INPUT_STEP` puis hCaptcha, 2e réponse `EMAIL_VERIFICATION_STEP` (code demandé) ; la page de connexion emblibrary contient toujours `canonical-login-url` et `csrf-token` (chemin de l'ESP encore présent). En-têtes du navigateur absents de l'ESP : `sec-fetch-*`, `priority`, `accept-encoding` (gzip, br, zstd) ; navigateur en Chrome/159, ESP annoncé Chrome/140. Interface officielle Shopify (recherche web 2026-12-22, shopify.dev/docs/api/customer) : « Customer Account API », connexion OAuth, mais l'identifiant client (`client_id`) doit être créé par la boutique (canal « Headless » ou appli) ; un client seul ne peut pas l'utiliser sans emblibrary. L'ESP se sert de l'identifiant de la page de compte d'emblibrary (`3d58bb62…`) en imitant le navigateur. Décision 2026-12-22 : copier dans l'ESP la session d'une connexion faite dans le navigateur est écarté en utilisation normale (inutilisable, autant télécharger à la main) ; admis pour un test. Réponse de la discussion d'origine (application Claude, 2026-12-22) sur la connexion réussie du 2026-11-26 : chemin `account.emblibrary.com` `/orders` → page de connexion → e-mail → code à 6 chiffres, jamais « Login with Shop » ; ni captcha ni vérification Cloudflare (robot repéré par la page, réponse normale quand même) ; seul obstacle : 429 « Verifying your connection... » après 4 demandes en ~20 min, aucun code envoyé. Traces complètes de `emb_test.py` (`log_<date>`) perdues (dossier temporaire vidé) ; il reste le résumé dans `docs/emblibrary/emblibrary-etude.md`. Dans le dépôt, `emb_test.py` écrit `log_<date>` à côté de lui (`docs/emblibrary/`, ignoré par git : `log_*/`) ; contient cookies et jetons, hors dépôt.

- Réponses du site emblibrary rencontrées (étude du 2026-11-26 et journaux du 2026-12-21) ; aujourd'hui seul 200 est traité comme réussi, tout le reste = échec avec message :

  | Code | Où | Signification | Comportement actuel | Comportement voulu |
  |---|---|---|---|---|
  | 200 | partout | réussi | suite | — |
  | 302 | `/orders` | renvoi vers la connexion | suivi automatiquement | — |
  | 401 | `/oauth/token` | session expirée | nouvelle connexion (e-mail + code) | à définir |
  | 406 | page demandée sans `Accept: text/html` | requête mal formée | aucun (ne doit pas arriver) | — |
  | 429 + `Cf-Mitigated: challenge` (`cType: 'managed'`) | `authorize`, POST du code | vérification Cloudflare « Verifying your connection... » | « page de connexion inattendue » / « code refusé » | à définir |

## À faire
### À tester sur la carte
- Bouton « Effacer la session » (Réglage > EmbLibrary, caché pendant une synchro) : efface les cookies de session emblibrary mémorisés, pour refaire les tests de connexion (2026-12-25).
### Page web
- WebSocket (demande du 2026-12-26) : revoir les données échangées, à optimiser (aujourd'hui l'état complet est envoyé à chaque changement, relu toutes les 0,3 s).
### emblibrary
- Journal détaillé (décision du 2026-12-21) : en un seul test, savoir ce qui ne va pas, sans multiplier les essais (risque de blocage). Tracer tout ce qui est réellement envoyé et reçu, y compris les en-têtes ajoutés par la bibliothèque (Host, Connection, Accept-Encoding, Content-Length, aujourd'hui absents du journal), corps complets, heure de chaque échange ; garder une trace de référence d'une connexion complète réussie (happy flow) pour comparer, et ne pas écraser le journal d'un essai réussi. Constat : aucune trace d'une connexion complète réussie n'existe (journal sur l'ESP non activé ce jour-là, traces du script PC `emb_test.py` du 2026-11-26 non gardées). À la prochaine connexion réussie par `emb_test.py`, garder le dossier `log_<date>` comme référence. Relancé le 2026-12-22 à 10:08 depuis le PC (même box) : connexion complète réussie (e-mail 200, code 200, callback, `/orders` 200, jeton 200, GraphQL 200, ZIP téléchargé) ; trace de référence : `docs/emblibrary/log_20261222_100850/` (12 échanges, hors dépôt, à garder). Le chemin de l'ESP fonctionne donc encore côté site. Comparaison avec les requêtes de l'ESP (code `emb.cpp` + bibliothèque HTTPClient du cœur 4.0.0) : adresses, cookie `_shopify_essential`, User-Agent, Accept, Accept-Language, Content-Type, X-CSRF-Token, Origin, Referer et corps identiques ; seules différences visibles : `Accept-Encoding: identity;q=1,chunked;q=0.1,*;q=0` (défaut HTTPClient) contre `identity` (Python), et la pile TLS (mbedTLS contre OpenSSL, empreinte différente, invisible dans les traces). Le PC a réussi après une nuit sans essai, alors que les échecs du 21/12 au soir (ESP et navigateur) suivaient plusieurs tentatives : la réussite du PC ne prouve pas que les requêtes de l'ESP sont en cause. Journal ESP du 21/12 (heures du site, GMT) comparé à la trace PC : même enchaînement et mêmes en-têtes ; en plus côté ESP, un appel `/oauth/token` avec l'ancienne session (401) avant `/orders` ; corps JSON sans espaces et `code` placé en dernier (Python : espaces, `code` après `step`) ; code envoyé 22 s après l'e-mail (22:39:19 → 22:39:41), 40 min après le 429 de 22:58 (heure de Paris). 2026-12-22 matin, après le test PC : synchro lancée depuis la page web de l'ESP, journal activé, sans rien changer au programme : réussie (10:21 à 10:22 heure de Paris, 6 motifs téléchargés) ; journal de référence de l'ESP gardé dans `docs/emblibrary/log_esp_20261222/journal.txt` (hors dépôt).
  - Journal détaillé : ajouter l'heure (heure de Paris) à chaque échange.
- Garde-fou 429 (seulement si le blocage s'avère dû aux tentatives rapprochées, hypothèse non retenue pour l'instant) : après un 429, refuser toute nouvelle connexion pendant quelques heures et afficher « bloqué par le site, réessayer après HH:MM ».
### Wi-Fi
- Revoir la première configuration Wi-Fi : après la connexion à la box, l'adresse IP de l'appareil n'est pas connue.

## Pistes d'optimisation (débits mesurés le 2026-11-29)
- Mesures : carte seule écriture 1,73-1,90 / lecture 2,30 Mo/s ; USB (PC) écriture 674 / lecture 813 Ko/s ; Wi-Fi seul (ports de test) 540-989 Ko/s ; FTP 556-634 Ko/s.
- USB : écriture en tâche de fond (accusé avant écriture, plus d'erreur remontée) ; paquets de 8 Ko (bibliothèques à recompiler) ; carte SD en 4 lignes (T-Dongle), USB et carte s'enchaînant sans se chevaucher.
- Wi-Fi : plafond probablement dû au cœur Arduino (Tutoduino : ×3 en ESP-IDF sur le même ESP32-S3) ; pistes : Arduino comme composant d'ESP-IDF (réglages réseau et USB recompilés), ou programme en ESP-IDF (esp_http_server, esp_tinyusb, nopnop2002/esp-idf-ftpServer, mdns, NVS ; OTA à refaire sans PlatformIO).

## Étapes
1. Wi-Fi + page web de réglages.
2. Carte SD + modes USB / WiFi (commutateur) + FTP.
3. Téléchargement des achats emblibrary.com.
4. Écran d'état.

## Méthode de travail
- Toujours répondre en français.
- Avant toute fonctionnalité ou choix technique : pré-étude courte (contraintes, philosophie des bibliothèques, options d'architecture et compromis), validation, puis implémentation étape par étape.
- Ne faire que ce qui est demandé ; toute modification non demandée est proposée avant d'être faite.
- Code simple, minimal, directement exécutable. Le code fonctionnel ne parle jamais de l'interface qui l'utilise.
