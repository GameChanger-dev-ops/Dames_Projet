#pragma once

// Deux copies de la partie, reliees par de vrais sockets sur cette machine : elles doivent
// rester identiques, meme quand des paquets se perdent en route.
// Renvoie 0 si tout est bon, sinon un code d'erreur (80 et plus).
int testReseau();
