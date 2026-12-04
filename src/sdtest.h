#pragma once
#include <Arduino.h>

// Test d'écriture puis de relecture de 8 Mo sur la SD (/_Cloud2USB_/test.bin, effacé ensuite), en tâche de fond.
void sdTestStart();
bool sdTestRunning();
String sdTestStatus();  // avancement, ou résultat du dernier test
