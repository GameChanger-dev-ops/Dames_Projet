#pragma once

// Format (FORMAT.md), fichiers et fil de sauvegarde. 0 si tout est bon,
// sinon un code de 30 a 49 qui dit quelle verification a echoue.
int testSauvegarde();

// Joue et sauvegarde sans s'arreter, jusqu'a ce que le processus soit tue.
int ecrireSansFin(const char* dossier);

// Affiche ce qu'on retrouve apres coup. Rend 0 si une partie valide est lisible.
int relireEtAfficher(const char* dossier);
