#pragma once

// Format du fichier reglages.sav : voir FORMAT.md. Ni disque ni son ici,
// seulement reglages <-> octets, donc testable en console.
namespace dames::son {

struct ReglagesAudio {
    float volumeMusique = 0.6f;
    float volumeEffets = 0.8f;
    bool coupe = false;
    bool pleinEcran = false;
    int langue = 0;  // 0 = celle de Windows, 1 = francais, 2 = anglais
};

constexpr int TAILLE_REGLAGES = 9;

void encoderReglages(const ReglagesAudio& r, unsigned char (&octets)[TAILLE_REGLAGES]);

// Ne modifie `r` que si le fichier est entier et valide.
bool decoderReglages(const unsigned char* octets, int taille, ReglagesAudio& r);

} // namespace dames::son
