#include "son/FormatReglages.hpp"

namespace dames::son {
namespace {

const unsigned char SIGNATURE[4] = {'D', 'S', 'O', 'N'};
constexpr unsigned char VERSION = 1;

// Volume garde en pourcentage entier, de 0 a 100.
unsigned char pourCent(float v) {
    if (v <= 0.0f) return 0;
    if (v >= 1.0f) return 100;
    return static_cast<unsigned char>(v * 100.0f + 0.5f);
}

// Octet de controle : change si un des huit premiers octets change.
unsigned char controle(const unsigned char* octets) {
    unsigned int somme = 0;
    for (int i = 0; i < TAILLE_REGLAGES - 1; ++i) somme += octets[i];
    return static_cast<unsigned char>(somme & 0xFFu);
}

} // namespace

void encoderReglages(const ReglagesAudio& r, unsigned char (&octets)[TAILLE_REGLAGES]) {
    for (int i = 0; i < 4; ++i) octets[i] = SIGNATURE[i];
    octets[4] = VERSION;
    octets[5] = pourCent(r.volumeMusique);
    octets[6] = pourCent(r.volumeEffets);
    // Bit 0 : son coupe. Bits 1 et 2 : langue. Un ancien fichier (0 ou 1) reste lisible.
    octets[7] = static_cast<unsigned char>((r.coupe ? 1 : 0) | (r.langue << 1) | (r.pleinEcran ? 8 : 0));
    octets[8] = controle(octets);
}

bool decoderReglages(const unsigned char* octets, int taille, ReglagesAudio& r) {
    if (octets == nullptr || taille != TAILLE_REGLAGES) return false;
    for (int i = 0; i < 4; ++i) {
        if (octets[i] != SIGNATURE[i]) return false;
    }
    if (octets[4] != VERSION || octets[8] != controle(octets)) return false;
    if (octets[5] > 100 || octets[6] > 100 || octets[7] > 13 || ((octets[7] >> 1) & 3) > 2) return false;
    r.volumeMusique = octets[5] / 100.0f;
    r.volumeEffets = octets[6] / 100.0f;
    r.coupe = (octets[7] & 1) != 0;
    r.langue = (octets[7] >> 1) & 3;
    r.pleinEcran = (octets[7] & 8) != 0;
    return true;
}

} // namespace dames::son
