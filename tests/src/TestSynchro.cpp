#include "TestSynchro.hpp"

#include "regles/Partie.hpp"

using dames::regles::Case;
using dames::regles::Couleur;
using dames::regles::Coup;
using dames::regles::Partie;
using dames::regles::SnapshotPartie;
using dames::regles::TypePiece;

// Compare deux etats champ par champ : tout le plateau, le trait, l'etat de
// la partie, le numero du tour et les deux pendules (egalite exacte : avec un
// pas de temps fixe, les deux copies font les memes calculs dans le meme ordre).
bool etatsIdentiques(const SnapshotPartie& a, const SnapshotPartie& b) {
    for (int l = 0; l < 10; ++l) {
        for (int c = 0; c < 10; ++c) {
            if (a.plateau[l][c].couleur != b.plateau[l][c].couleur) return false;
            if (a.plateau[l][c].type != b.plateau[l][c].type) return false;
        }
    }
    return a.trait == b.trait
        && a.etat == b.etat
        && a.numeroTour == b.numeroTour
        && a.pendule.tempsRestantBlanc == b.pendule.tempsRestantBlanc
        && a.pendule.tempsRestantNoir == b.pendule.tempsRestantNoir
        && a.pendule.active == b.pendule.active;
}

namespace {

int compterPieces(const SnapshotPartie& s, Couleur couleur) {
    int n = 0;
    for (int l = 0; l < 10; ++l) {
        for (int c = 0; c < 10; ++c) {
            if (s.plateau[l][c].couleur == couleur) ++n;
        }
    }
    return n;
}

Coup deplacement(int l1, int c1, int l2, int c2) {
    Coup coup{};
    coup.origine = Case{l1, c1};
    coup.destination = Case{l2, c2};
    return coup;
}

Coup prise(int l1, int c1, int lPrise, int cPrise, int l2, int c2) {
    Coup coup = deplacement(l1, c1, l2, c2);
    coup.captures[0] = Case{lPrise, cPrise};
    coup.nbCaptures = 1;
    return coup;
}

} // namespace

int testDeuxCopiesIdentiques() {
    Partie hote;
    Partie client;

    // Le scenario ecrit d'avance : des deplacements, une prise de chaque cote,
    // et des temps de reflexion differents entre les coups.
    const Coup scenario[] = {
        deplacement(6, 1, 5, 2),   // Blanc avance
        deplacement(3, 4, 4, 3),   // Noir avance
        prise(5, 2, 4, 3, 3, 4),   // Blanc prend le pion noir en (4,3)
        prise(2, 5, 3, 4, 4, 3),   // Noir reprend le pion blanc en (3,4)
        deplacement(6, 3, 5, 4),   // Blanc avance
        deplacement(3, 2, 4, 1),   // Noir avance
    };
    const double reflexion[] = {0.05, 0.30, 1.70, 0.016, 2.25, 0.90};
    const int nbCoups = sizeof(scenario) / sizeof(scenario[0]);

    for (int i = 0; i < nbCoups; ++i) {
        hote.avancerTemps(reflexion[i]);
        client.avancerTemps(reflexion[i]);

        const bool okHote = hote.appliquerCoup(scenario[i]);
        const bool okClient = client.appliquerCoup(scenario[i]);
        if (!okHote || !okClient) return 10;          // un coup du scenario refuse
        if (hote.nombreEvenements() != client.nombreEvenements()) return 11;
        if (!etatsIdentiques(hote.snapshot(), client.snapshot())) return 12;

        hote.effacerEvenements();
        client.effacerEvenements();
    }

    // Un coup interdit (Noir n'a pas le trait) doit etre refuse par les deux
    // copies, sans rien changer a leur etat.
    const SnapshotPartie avant = hote.snapshot();
    const Coup interdit = deplacement(3, 0, 4, 1);
    if (hote.appliquerCoup(interdit) || client.appliquerCoup(interdit)) return 13;
    if (!etatsIdentiques(hote.snapshot(), avant)) return 14;
    if (!etatsIdentiques(hote.snapshot(), client.snapshot())) return 15;

    // L'etat final attendu, verifie a la main : chaque camp a perdu un pion,
    // le pion noir qui a repris est en (4,3), et c'est a Blanc de jouer.
    const SnapshotPartie& fin = hote.snapshot();
    if (compterPieces(fin, Couleur::Blanc) != 19) return 16;
    if (compterPieces(fin, Couleur::Noir) != 19) return 17;
    if (fin.plateau[4][3].couleur != Couleur::Noir) return 18;
    if (fin.plateau[4][3].type != TypePiece::Pion) return 19;
    if (fin.plateau[3][4].couleur != Couleur::Vide) return 20;
    if (fin.trait != Couleur::Blanc || fin.numeroTour != nbCoups) return 21;

    // Les pendules ont bien decompte (chaque joueur a reflechi pendant son tour).
    if (!(fin.pendule.tempsRestantBlanc < 300.0)) return 22;
    if (!(fin.pendule.tempsRestantNoir < 300.0)) return 23;

    return 0;
}
