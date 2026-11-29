#pragma once

// Ports de test du débit Wi-Fi, avec ou sans la SD (PC : nc) :
// 5001 envoie 8 Mo depuis la mémoire, 5002 reçoit et jette,
// 5003 reçoit et écrit dans Cloud2USB/test.bin, 5004 envoie ce fichier puis l'efface (SD : mode WiFi seulement).
void startNetTest();
void handleNetTest();
