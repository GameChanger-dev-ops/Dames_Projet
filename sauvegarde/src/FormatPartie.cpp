#include "sauvegarde/FormatPartie.hpp"

#include "NKMemory/NkUtils.h"

using namespace dames::regles;
using nkentseu::float64;
using nkentseu::uint32;
using nkentseu::uint64;
using nkentseu::uint8;
using nkentseu::usize;

namespace dames::sauvegarde {
namespace {

const uint8 SIGNATURE[4] = {'D', 'A', 'M', 'E'};

// Les nombres sont ecrits octet par octet, le plus petit poids d'abord : le
// fichier ne depend ni du compilateur ni du remplissage des structures.
struct Ecriture {
    uint8* p;
    void entier(uint64 v, int nbOctets) {
        for (int i = 0; i < nbOctets; ++i) *p++ = static_cast<uint8>(v >> (8 * i));
    }
    // Les 8 octets du double sont gardes tels quels : la pendule revient exacte.
    void reel(float64 v) {
        uint64 bits = 0;
        nkentseu::memory::NkMemCopy(&bits, &v, sizeof(bits));
        entier(bits, 8);
    }
};

struct Relecture {
    const uint8* p;
    uint64 entier(int nbOctets) {
        uint64 v = 0;
        for (int i = 0; i < nbOctets; ++i) v |= static_cast<uint64>(*p++) << (8 * i);
        return v;
    }
    float64 reel() {
        const uint64 bits = entier(8);
        float64 v = 0.0;
        nkentseu::memory::NkMemCopy(&v, &bits, sizeof(v));
        return v;
    }
};

// Somme de controle FNV-1a : un seul octet change et la somme ne tombe plus juste.
uint32 somme(const uint8* octets, usize taille) {
    uint32 h = 2166136261u;
    for (usize i = 0; i < taille; ++i) h = (h ^ octets[i]) * 16777619u;
    return h;
}

// Les codes du fichier sont fixes ici, et non pris dans les enum de regles/ :
// si l'ordre d'un enum change un jour, les anciennes sauvegardes restent lisibles.
uint8 codeCouleur(Couleur c) { return c == Couleur::Blanc ? 1 : c == Couleur::Noir ? 2 : 0; }

uint8 codePiece(const Piece& p) {
    if (p.couleur == Couleur::Vide || p.type == TypePiece::Aucune) return 0;
    const uint8 pion = (p.couleur == Couleur::Blanc) ? 1 : 3;
    return p.type == TypePiece::Dame ? pion + 1 : pion;
}

uint8 codeEtat(EtatPartie e) {
    switch (e) {
        case EtatPartie::VictoireBlanc: return 1;
        case EtatPartie::VictoireNoir:  return 2;
        case EtatPartie::Nulle:         return 3;
        default:                        return 0;
    }
}

const Piece PIECES[5] = {
    Piece{},
    Piece{Couleur::Blanc, TypePiece::Pion}, Piece{Couleur::Blanc, TypePiece::Dame},
    Piece{Couleur::Noir, TypePiece::Pion},  Piece{Couleur::Noir, TypePiece::Dame},
};
const EtatPartie ETATS[4] = {EtatPartie::EnCours, EtatPartie::VictoireBlanc,
                             EtatPartie::VictoireNoir, EtatPartie::Nulle};

} // namespace

void encoder(const SnapshotPartie& partie, uint32 sequence, uint8 (&octets)[TAILLE_FICHIER]) {
    Ecriture e{octets};
    for (uint8 c : SIGNATURE) e.entier(c, 1);
    e.entier(VERSION_FORMAT, 4);
    e.entier(sequence, 4);
    e.entier(codeCouleur(partie.trait), 1);
    e.entier(codeEtat(partie.etat), 1);
    e.entier(partie.pendule.active ? 1 : 0, 1);
    e.entier(static_cast<uint32>(partie.numeroTour), 4);
    e.reel(partie.pendule.tempsRestantBlanc);
    e.reel(partie.pendule.tempsRestantNoir);
    for (int l = 0; l < 10; ++l) {
        for (int c = 0; c < 10; ++c) e.entier(codePiece(partie.plateau[l][c]), 1);
    }
    e.entier(somme(octets, TAILLE_FICHIER - 4), 4);
}

Lecture decoder(const uint8* octets, usize taille, SnapshotPartie& partie, uint32& sequence) {
    if (octets == nullptr || taille < 8) return Lecture::Abimee;
    Relecture r{octets};
    for (uint8 c : SIGNATURE) {
        if (r.entier(1) != c) return Lecture::Abimee;
    }
    // La version d'abord : elle dit comment lire tout ce qui suit.
    const uint32 version = static_cast<uint32>(r.entier(4));
    if (version > VERSION_FORMAT) return Lecture::VersionInconnue;
    if (version != 1 || taille != TAILLE_FICHIER) return Lecture::Abimee;

    Relecture fin{octets + TAILLE_FICHIER - 4};
    if (fin.entier(4) != somme(octets, TAILLE_FICHIER - 4)) return Lecture::Abimee;

    SnapshotPartie lue{};
    const uint32 seq = static_cast<uint32>(r.entier(4));
    const uint64 trait = r.entier(1);
    const uint64 etat = r.entier(1);
    if ((trait != 1 && trait != 2) || etat > 3) return Lecture::Abimee;
    lue.trait = (trait == 1) ? Couleur::Blanc : Couleur::Noir;
    lue.etat = ETATS[etat];
    lue.pendule.active = r.entier(1) != 0;
    lue.numeroTour = static_cast<i32>(r.entier(4));
    lue.pendule.tempsRestantBlanc = r.reel();
    lue.pendule.tempsRestantNoir = r.reel();
    for (int l = 0; l < 10; ++l) {
        for (int c = 0; c < 10; ++c) {
            const uint64 code = r.entier(1);
            if (code > 4) return Lecture::Abimee;
            lue.plateau[l][c] = PIECES[code];
        }
    }
    partie = lue;
    sequence = seq;
    return Lecture::Ok;
}

} // namespace dames::sauvegarde
