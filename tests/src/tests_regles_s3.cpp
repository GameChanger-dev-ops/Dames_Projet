#include "regles/Partie.hpp"

namespace dames::tests {

using regles::Case;
using regles::Couleur;
using regles::Coup;
using regles::EtatPartie;
using regles::Partie;
using regles::Piece;
using regles::SnapshotPartie;
using regles::TypeEvenement;
using regles::TypePiece;

namespace {

SnapshotPartie plateauVide(Couleur trait) {
    SnapshotPartie snap{};
    snap.trait = trait;
    snap.etat = EtatPartie::EnCours;
    snap.pendule.active = false;
    return snap;
}

} // namespace

// Codes d'erreur :
//  101 : coup sans prise accepté alors qu'une prise existe
//  102 : petite rafle acceptée alors qu'une rafle plus longue existe
//  103 : dame autorisée à traverser une pièce adverse sans capture
//  104 : captures falsifiées non ignorées / score ou événements incohérents
//  105 : victoire par absence de pièces adverses manquante
//  106 : victoire par absence de coup légal manquante
int executerTestsReglesS3() {
    // 1) Prise obligatoire : Blanc peut prendre en (4,3) -> (2,5), coup simple (5,4)->(4,5) refusé
    {
        SnapshotPartie snap = plateauVide(Couleur::Blanc);
        snap.plateau[5][4] = Piece{Couleur::Blanc, TypePiece::Pion};
        snap.plateau[4][3] = Piece{Couleur::Noir, TypePiece::Pion};
        snap.plateau[5][6] = Piece{Couleur::Blanc, TypePiece::Pion};

        Partie p;
        p.chargerSnapshot(snap);

        Coup coupSimple{Case{5, 6}, Case{4, 7}, {}, 0, false};
        if (p.estCoupLegal(coupSimple) || p.appliquerCoup(coupSimple)) {
            return 101;
        }
    }

    // 2) Rafle maximale : une chaîne de 2 prises existe, une prise simple (1) est refusée
    {
        SnapshotPartie snap = plateauVide(Couleur::Blanc);
        snap.plateau[6][1] = Piece{Couleur::Blanc, TypePiece::Pion};
        snap.plateau[5][2] = Piece{Couleur::Noir, TypePiece::Pion};
        snap.plateau[3][4] = Piece{Couleur::Noir, TypePiece::Pion};
        // Autre pion qui n'a qu'une prise simple
        snap.plateau[6][7] = Piece{Couleur::Blanc, TypePiece::Pion};
        snap.plateau[5][8] = Piece{Couleur::Noir, TypePiece::Pion};

        Partie p;
        p.chargerSnapshot(snap);

        Coup petiteRafle{Case{6, 7}, Case{4, 9}, {}, 0, false};
        if (p.estCoupLegal(petiteRafle) || p.appliquerCoup(petiteRafle)) {
            return 102;
        }
    }

    // 3) Dame bloquée : pièce sur la diagonale sans case vide derrière
    {
        SnapshotPartie snap = plateauVide(Couleur::Blanc);
        snap.plateau[7][2] = Piece{Couleur::Blanc, TypePiece::Dame};
        snap.plateau[5][4] = Piece{Couleur::Noir, TypePiece::Pion};
        snap.plateau[4][5] = Piece{Couleur::Noir, TypePiece::Pion};

        Partie p;
        p.chargerSnapshot(snap);

        Coup traverser{Case{7, 2}, Case{3, 6}, {}, 0, false};
        if (p.estCoupLegal(traverser) || p.appliquerCoup(traverser)) {
            return 103;
        }
    }

    // 4) Recalcul des captures & score : coup.captures falsifié ignoré
    {
        SnapshotPartie snap = plateauVide(Couleur::Blanc);
        snap.plateau[5][4] = Piece{Couleur::Blanc, TypePiece::Pion};
        snap.plateau[4][3] = Piece{Couleur::Noir, TypePiece::Pion};
        snap.plateau[2][1] = Piece{Couleur::Noir, TypePiece::Pion};

        Partie p;
        p.chargerSnapshot(snap);

        Coup falsifie{};
        falsifie.origine = Case{5, 4};
        falsifie.destination = Case{1, 0};
        falsifie.nbCaptures = 1;
        falsifie.captures[0] = Case{0, 9}; // fausse case

        if (!p.appliquerCoup(falsifie)) {
            return 104;
        }
        if (p.snapshot().scoreBlanc < 1 || p.snapshot().plateau[0][9].couleur != Couleur::Vide) {
            return 104;
        }
    }

    // 5) Victoire par absence de pièces adverses
    {
        SnapshotPartie snap = plateauVide(Couleur::Blanc);
        snap.plateau[5][4] = Piece{Couleur::Blanc, TypePiece::Pion};
        snap.plateau[4][3] = Piece{Couleur::Noir, TypePiece::Pion};

        Partie p;
        p.chargerSnapshot(snap);

        Coup priseFinale{Case{5, 4}, Case{3, 2}, {}, 0, false};
        if (!p.appliquerCoup(priseFinale)) {
            return 105;
        }
        if (p.snapshot().etat != EtatPartie::VictoireBlanc) {
            return 105;
        }
    }

    // 6) Victoire par blocage (aucun coup légal pour l'adversaire)
    {
        SnapshotPartie snap = plateauVide(Couleur::Blanc);
        snap.plateau[1][0] = Piece{Couleur::Blanc, TypePiece::Pion};
        snap.plateau[1][2] = Piece{Couleur::Blanc, TypePiece::Pion};
        snap.plateau[2][3] = Piece{Couleur::Blanc, TypePiece::Pion};  // ferme la prise en (2,3)
        snap.plateau[7][6] = Piece{Couleur::Blanc, TypePiece::Pion};  // le pion qui joue
        snap.plateau[0][1] = Piece{Couleur::Noir, TypePiece::Pion};

        Partie p;
        p.chargerSnapshot(snap);

        Coup coupBlanc{Case{7, 6}, Case{6, 7}, {}, 0, false};
        if (!p.appliquerCoup(coupBlanc)) {
            return 106;
        }
        if (p.snapshot().etat != EtatPartie::VictoireBlanc) {
            return 106;
        }
    }

    // 7) Les pieces prises restent sur le damier jusqu'a la fin de la rafle
    {
        SnapshotPartie snap = plateauVide(Couleur::Blanc);
        snap.plateau[0][1] = Piece{Couleur::Blanc, TypePiece::Dame};
        snap.plateau[9][4] = Piece{Couleur::Noir, TypePiece::Pion};
        snap.plateau[7][2] = Piece{Couleur::Noir, TypePiece::Pion};
        snap.plateau[3][4] = Piece{Couleur::Noir, TypePiece::Pion};
        snap.plateau[1][8] = Piece{Couleur::Noir, TypePiece::Pion};

        Partie p;
        p.chargerSnapshot(snap);

        // Deux prises au maximum. En enlevant les pions au fur et a mesure,
        // la dame en trouverait une troisieme.
        Coup rafle{Case{0, 1}, Case{0, 9}, {}, 0, false};
        if (!p.appliquerCoup(rafle) || p.snapshot().scoreBlanc != 2) {
            return 107;
        }
    }

    // 8) Un pion qui atteint la derniere rangee en pleine rafle continue en pion
    {
        SnapshotPartie snap = plateauVide(Couleur::Blanc);
        snap.plateau[2][3] = Piece{Couleur::Blanc, TypePiece::Pion};
        snap.plateau[1][4] = Piece{Couleur::Noir, TypePiece::Pion};
        snap.plateau[3][8] = Piece{Couleur::Noir, TypePiece::Pion};  // a portee d'une dame seulement

        Partie p;
        p.chargerSnapshot(snap);

        // Une seule prise, puis le pion est promu parce que son coup finit la.
        Coup prise{Case{2, 3}, Case{0, 5}, {}, 0, false};
        if (!p.appliquerCoup(prise) || p.snapshot().scoreBlanc != 1 ||
            p.snapshot().plateau[0][5].type != TypePiece::Dame) {
            return 108;
        }
    }

    // 9) Deux rafles aussi longues : le joueur choisit celle qu'il veut
    {
        SnapshotPartie snap = plateauVide(Couleur::Blanc);
        snap.plateau[5][4] = Piece{Couleur::Blanc, TypePiece::Pion};
        snap.plateau[4][3] = Piece{Couleur::Noir, TypePiece::Pion};
        snap.plateau[4][5] = Piece{Couleur::Noir, TypePiece::Pion};

        Partie gauche;
        gauche.chargerSnapshot(snap);
        Partie droite;
        droite.chargerSnapshot(snap);

        if (!gauche.appliquerCoup(Coup{Case{5, 4}, Case{3, 2}, {}, 0, false}) ||
            !droite.appliquerCoup(Coup{Case{5, 4}, Case{3, 6}, {}, 0, false})) {
            return 109;
        }
    }

    return 0;
}

} // namespace dames::tests