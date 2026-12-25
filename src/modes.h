#pragma once
#include <stdint.h>
#include "storage.h"

// Noms et couleurs des modes montrés à l'utilisateur (page web, écran, LED) : à changer ici seulement.
inline const char *modeName(Mode m) { return m == Mode::USB ? "USB" : m == Mode::Sync ? "Achats" : "Partage"; }
inline uint32_t modeColor(Mode m) { return m == Mode::USB ? 0x149646 : m == Mode::Sync ? 0x1E5ADC : 0xFF8C00; }  // 0xRRGGBB
