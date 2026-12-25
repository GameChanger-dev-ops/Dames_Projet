#pragma once

#include "NKCore/NkTypes.h"
#include "regles/Partie.hpp"

// Le format du fichier de sauvegarde, octet par octet : voir FORMAT.md.
// Ici, ni disque ni fil : seulement partie <-> suite d'octets, donc testable.
namespace dames::sauvegarde {

constexpr nkentseu::uint32 VERSION_FORMAT = 1;
constexpr nkentseu::usize TAILLE_FICHIER = 139;

enum class Lecture {
    Ok,
    Absente,          // pas de fichier
    Abimee,           // fichier coupe, ou un octet a change
    VersionInconnue   // ecrit par une version plus recente du jeu
};

// `sequence` numerote les sauvegardes : la plus grande est la plus recente.
void encoder(const dames::regles::SnapshotPartie& partie, nkentseu::uint32 sequence,
             nkentseu::uint8 (&octets)[TAILLE_FICHIER]);

// Ne modifie `partie` et `sequence` que si le resultat est Lecture::Ok.
Lecture decoder(const nkentseu::uint8* octets, nkentseu::usize taille,
                dames::regles::SnapshotPartie& partie, nkentseu::uint32& sequence);

} // namespace dames::sauvegarde
