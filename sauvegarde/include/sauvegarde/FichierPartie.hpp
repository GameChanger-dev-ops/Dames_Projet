#pragma once

#include "NKFileSystem/NkPath.h"
#include "sauvegarde/FormatPartie.hpp"

// Deux fichiers ecrits a tour de role : partie_0.sav et partie_1.sav.
// La sauvegarde numero n va dans le fichier n % 2, donc jamais dans celui de
// la sauvegarde n - 1. Si le jeu est tue pendant une ecriture, seul le fichier
// en cours est abime ; l'autre contient toujours la partie precedente.
namespace dames::sauvegarde {

// %APPDATA%/CrossroadCheckers : inscriptible meme si le jeu ne l'est pas.
nkentseu::NkPath dossierParDefaut();

nkentseu::NkPath cheminFichier(const nkentseu::NkPath& dossier, nkentseu::uint32 sequence);

bool ecrire(const nkentseu::NkPath& dossier, const dames::regles::SnapshotPartie& partie,
            nkentseu::uint32 sequence);

Lecture lireUn(const nkentseu::NkPath& fichier, dames::regles::SnapshotPartie& partie,
               nkentseu::uint32& sequence);

// Rend la plus recente des deux sauvegardes valides.
Lecture lire(const nkentseu::NkPath& dossier, dames::regles::SnapshotPartie& partie,
             nkentseu::uint32& sequence);

} // namespace dames::sauvegarde
