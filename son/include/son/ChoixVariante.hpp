#pragma once

// Tirage d'une variante de bruitage, jamais deux fois la meme de suite.
// Le hasard reste dans le son : la logique du jeu n'en depend pas.
namespace dames::son {

inline int choisirVariante(unsigned int& graine, int derniere, int nombre) {
    if (nombre <= 1) return 0;
    graine ^= graine << 13;  // xorshift 32 bits
    graine ^= graine >> 17;
    graine ^= graine << 5;
    if (derniere < 0 || derniere >= nombre) {
        return static_cast<int>(graine % static_cast<unsigned int>(nombre));
    }
    // On tire parmi les autres, puis on saute la derniere.
    const int tirage = static_cast<int>(graine % static_cast<unsigned int>(nombre - 1));
    return tirage >= derniere ? tirage + 1 : tirage;
}

} // namespace dames::son
