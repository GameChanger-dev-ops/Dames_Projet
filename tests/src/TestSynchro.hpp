#pragma once

#include "regles/Partie.hpp"

// Test de non-divergence : deux copies de la logique (regles/), nourries des
// memes entrees (memes coups, memes pas de temps), doivent finir dans
// exactement le meme etat. C'est ce que le reseau suppose : l'hote et le
// client rejouent les memes coups chacun de leur cote.
//
// Renvoie 0 si tout est bon, sinon un code d'erreur (10 et plus) qui dit
// quelle verification a echoue.
int testDeuxCopiesIdentiques();

// Compare deux etats champ par champ, pendules comprises (egalite exacte).
bool etatsIdentiques(const dames::regles::SnapshotPartie& a, const dames::regles::SnapshotPartie& b);
