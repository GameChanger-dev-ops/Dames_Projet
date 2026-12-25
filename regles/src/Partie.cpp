#include "regles/Partie.hpp"

namespace dames::regles {

namespace {

inline bool dansGrille(i32 r, i32 c) {
    return r >= 0 && r < 10 && c >= 0 && c < 10;
}

inline Couleur adversaireDe(Couleur c) {
    if (c == Couleur::Blanc) return Couleur::Noir;
    if (c == Couleur::Noir) return Couleur::Blanc;
    return Couleur::Vide;
}

inline i32 absI32(i32 v) {
    return v < 0 ? -v : v;
}

inline i32 signeI32(i32 v) {
    return (v > 0) - (v < 0);
}

struct ChainResult {
    i32 nbCaptures = 0;
    Case destination{-1, -1};
    Case captures[20]{};
};

void explorerChaines(
    const Piece plateau[10][10],
    Couleur joueur,
    i32 r,
    i32 c,
    bool estDame,
    bool utilisee[10][10],
    Case courantCaps[20],
    i32 courantCount,
    ChainResult& meilleur
) {
    const Couleur adv = adversaireDe(joueur);
    const i32 dirs[4][2] = { {-1, -1}, {-1, 1}, {1, -1}, {1, 1} };
    bool extensionTrouvee = false;

    for (i32 d = 0; d < 4; ++d) {
        const i32 dr = dirs[d][0];
        const i32 dc = dirs[d][1];

        if (!estDame) {
            const i32 mr = r + dr;
            const i32 mc = c + dc;
            const i32 lr = r + 2 * dr;
            const i32 lc = c + 2 * dc;
            if (!dansGrille(lr, lc)) continue;
            if (utilisee[mr][mc]) continue;
            if (plateau[mr][mc].couleur != adv) continue;
            if (plateau[lr][lc].couleur != Couleur::Vide) continue;

            extensionTrouvee = true;
            utilisee[mr][mc] = true;
            courantCaps[courantCount] = Case{mr, mc};

            Piece copie[10][10]{};
            for (i32 i = 0; i < 10; ++i) {
                for (i32 j = 0; j < 10; ++j) {
                    copie[i][j] = plateau[i][j];
                }
            }
            copie[r][c] = Piece{};
            copie[mr][mc] = Piece{};
            bool promu = false;
            TypePiece nextType = TypePiece::Pion;
            if ((joueur == Couleur::Blanc && lr == 0) || (joueur == Couleur::Noir && lr == 9)) {
                nextType = TypePiece::Dame;
                promu = true;
            }
            copie[lr][lc] = Piece{joueur, nextType};

            explorerChaines(copie, joueur, lr, lc, estDame || promu, utilisee, courantCaps, courantCount + 1, meilleur);
            utilisee[mr][mc] = false;
        } else {
            i32 cr = r + dr;
            i32 cc = c + dc;
            while (dansGrille(cr, cc) && plateau[cr][cc].couleur == Couleur::Vide) {
                cr += dr;
                cc += dc;
            }
            if (!dansGrille(cr, cc)) continue;
            if (utilisee[cr][cc]) continue;
            if (plateau[cr][cc].couleur != adv) continue;

            i32 lr = cr + dr;
            i32 lc = cc + dc;
            while (dansGrille(lr, lc) && plateau[lr][lc].couleur == Couleur::Vide) {
                extensionTrouvee = true;
                utilisee[cr][cc] = true;
                courantCaps[courantCount] = Case{cr, cc};

                Piece copie[10][10]{};
                for (i32 i = 0; i < 10; ++i) {
                    for (i32 j = 0; j < 10; ++j) {
                        copie[i][j] = plateau[i][j];
                    }
                }
                copie[r][c] = Piece{};
                copie[cr][cc] = Piece{};
                copie[lr][lc] = Piece{joueur, TypePiece::Dame};

                explorerChaines(copie, joueur, lr, lc, true, utilisee, courantCaps, courantCount + 1, meilleur);
                utilisee[cr][cc] = false;

                lr += dr;
                lc += dc;
            }
        }
    }

    if (!extensionTrouvee && courantCount > meilleur.nbCaptures) {
        meilleur.nbCaptures = courantCount;
        meilleur.destination = Case{r, c};
        for (i32 i = 0; i < courantCount && i < 20; ++i) {
            meilleur.captures[i] = courantCaps[i];
        }
    }
}

bool estDeplacementSimpleValide(const Piece plateau[10][10], Couleur joueur, Case orig, Case dest) {
    const Piece p = plateau[orig.ligne][orig.colonne];
    if (p.type == TypePiece::Aucune || p.couleur != joueur) return false;
    if (plateau[dest.ligne][dest.colonne].couleur != Couleur::Vide) return false;

    const i32 dr = dest.ligne - orig.ligne;
    const i32 dc = dest.colonne - orig.colonne;
    if (absI32(dr) != absI32(dc) || dr == 0) return false;

    if (p.type == TypePiece::Pion) {
        if (absI32(dr) != 1) return false;
        const i32 dirAttendue = (joueur == Couleur::Blanc) ? -1 : 1;
        return dr == dirAttendue;
    }

    const i32 sr = signeI32(dr);
    const i32 sc = signeI32(dc);
    i32 r = orig.ligne + sr;
    i32 c = orig.colonne + sc;
    while (r != dest.ligne && c != dest.colonne) {
        if (plateau[r][c].couleur != Couleur::Vide) return false;
        r += sr;
        c += sc;
    }
    return true;
}

} // namespace

Partie::Partie() {
    reinitialiser();
}

void Partie::reinitialiser() {
    m_snapshot = SnapshotPartie{};
    m_accumulateur = 0.0;
    m_nbEvenements = 0;
    m_sequenceEvent = 0;
    initialiserPlateauStandard();
}

void Partie::initialiserPlateauStandard() {
    for (i32 r = 0; r < 10; ++r) {
        for (i32 c = 0; c < 10; ++c) {
            m_snapshot.plateau[r][c] = Piece{};
            const bool caseSombre = ((r + c) % 2) == 1;
            if (!caseSombre) continue;
            if (r < 4) {
                m_snapshot.plateau[r][c] = Piece{Couleur::Noir, TypePiece::Pion};
            } else if (r > 5) {
                m_snapshot.plateau[r][c] = Piece{Couleur::Blanc, TypePiece::Pion};
            }
        }
    }
    m_snapshot.trait = Couleur::Blanc;
    m_snapshot.etat = EtatPartie::EnCours;
    m_snapshot.scoreBlanc = 0;
    m_snapshot.scoreNoir = 0;
    m_snapshot.pendule.active = true;
}

void Partie::avancerTemps(double dtSecondes) {
    if (dtSecondes <= 0.0) return;
    m_accumulateur += dtSecondes;
    while (m_accumulateur >= PAS_FIXE_SECONDES) {
        m_accumulateur -= PAS_FIXE_SECONDES;
        pasFixe();
    }
}

void Partie::pasFixe() {
    if (m_snapshot.etat != EtatPartie::EnCours || !m_snapshot.pendule.active) return;
    if (m_snapshot.trait == Couleur::Blanc) {
        m_snapshot.pendule.tempsRestantBlanc -= PAS_FIXE_SECONDES;
        if (m_snapshot.pendule.tempsRestantBlanc <= 0.0) {
            m_snapshot.pendule.tempsRestantBlanc = 0.0;
            m_snapshot.etat = EtatPartie::VictoireNoir;
            pousserEvenement(TypeEvenement::FinPartie, Couleur::Noir, {}, {});
        }
    } else {
        m_snapshot.pendule.tempsRestantNoir -= PAS_FIXE_SECONDES;
        if (m_snapshot.pendule.tempsRestantNoir <= 0.0) {
            m_snapshot.pendule.tempsRestantNoir = 0.0;
            m_snapshot.etat = EtatPartie::VictoireBlanc;
            pousserEvenement(TypeEvenement::FinPartie, Couleur::Blanc, {}, {});
        }
    }
}

i32 Partie::maxCapturesDisponibles(Couleur joueur) const {
    i32 maxCaps = 0;
    for (i32 r = 0; r < 10; ++r) {
        for (i32 c = 0; c < 10; ++c) {
            const Piece p = m_snapshot.plateau[r][c];
            if (p.couleur != joueur || p.type == TypePiece::Aucune) continue;
            bool utilisee[10][10]{};
            Case courant[20]{};
            ChainResult res{};
            explorerChaines(m_snapshot.plateau, joueur, r, c, p.type == TypePiece::Dame, utilisee, courant, 0, res);
            if (res.nbCaptures > maxCaps) {
                maxCaps = res.nbCaptures;
            }
        }
    }
    return maxCaps;
}

bool Partie::trouverMeilleurCoup(Couleur joueur, Case origine, Case destination, Coup& outCoup) const {
    const Piece p = m_snapshot.plateau[origine.ligne][origine.colonne];
    if (p.couleur != joueur || p.type == TypePiece::Aucune) return false;

    bool utilisee[10][10]{};
    Case courant[20]{};
    ChainResult res{};
    explorerChaines(m_snapshot.plateau, joueur, origine.ligne, origine.colonne, p.type == TypePiece::Dame, utilisee, courant, 0, res);

    if (res.nbCaptures > 0) {
        outCoup.origine = origine;
        outCoup.destination = res.destination;
        outCoup.nbCaptures = res.nbCaptures;
        for (i32 i = 0; i < res.nbCaptures && i < 20; ++i) {
            outCoup.captures[i] = res.captures[i];
        }
        return res.destination.ligne == destination.ligne &&
               res.destination.colonne == destination.colonne;
    }
    return false;
}

bool Partie::joueurACoupLegal(Couleur joueur) const {
    if (maxCapturesDisponibles(joueur) > 0) return true;
    for (i32 r = 0; r < 10; ++r) {
        for (i32 c = 0; c < 10; ++c) {
            const Piece p = m_snapshot.plateau[r][c];
            if (p.couleur != joueur || p.type == TypePiece::Aucune) continue;
            const i32 dirs[4][2] = { {-1, -1}, {-1, 1}, {1, -1}, {1, 1} };
            for (i32 d = 0; d < 4; ++d) {
                i32 nr = r + dirs[d][0];
                i32 nc = c + dirs[d][1];
                while (dansGrille(nr, nc)) {
                    if (estDeplacementSimpleValide(m_snapshot.plateau, joueur, Case{r, c}, Case{nr, nc})) {
                        return true;
                    }
                    if (p.type == TypePiece::Pion) break;
                    nr += dirs[d][0];
                    nc += dirs[d][1];
                }
            }
        }
    }
    return false;
}

i32 Partie::compterPieces(Couleur joueur) const {
    i32 count = 0;
    for (i32 r = 0; r < 10; ++r) {
        for (i32 c = 0; c < 10; ++c) {
            if (m_snapshot.plateau[r][c].couleur == joueur) {
                ++count;
            }
        }
    }
    return count;
}

void Partie::verifierFinDePartie() {
    const Couleur suivant = m_snapshot.trait;
    const i32 piecesBlanc = compterPieces(Couleur::Blanc);
    const i32 piecesNoir = compterPieces(Couleur::Noir);

    if (piecesNoir == 0) {
        m_snapshot.etat = EtatPartie::VictoireBlanc;
        pousserEvenement(TypeEvenement::FinPartie, Couleur::Blanc, {}, {});
        return;
    }
    if (piecesBlanc == 0) {
        m_snapshot.etat = EtatPartie::VictoireNoir;
        pousserEvenement(TypeEvenement::FinPartie, Couleur::Noir, {}, {});
        return;
    }
    if (!joueurACoupLegal(suivant)) {
        const Couleur gagnant = adversaireDe(suivant);
        m_snapshot.etat = (gagnant == Couleur::Blanc) ? EtatPartie::VictoireBlanc : EtatPartie::VictoireNoir;
        pousserEvenement(TypeEvenement::FinPartie, gagnant, {}, {});
    }
}

bool Partie::estCoupLegal(const Coup& coup) const {
    if (m_snapshot.etat != EtatPartie::EnCours) return false;
    if (!dansGrille(coup.origine.ligne, coup.origine.colonne)) return false;
    if (!dansGrille(coup.destination.ligne, coup.destination.colonne)) return false;

    const Piece p = m_snapshot.plateau[coup.origine.ligne][coup.origine.colonne];
    if (p.couleur != m_snapshot.trait || p.type == TypePiece::Aucune) return false;
    if (m_snapshot.plateau[coup.destination.ligne][coup.destination.colonne].couleur != Couleur::Vide) return false;

    const i32 maxCaps = maxCapturesDisponibles(m_snapshot.trait);
    Coup calcul{};
    const bool aCapture = trouverMeilleurCoup(m_snapshot.trait, coup.origine, coup.destination, calcul);

    if (maxCaps > 0) {
        if (!aCapture || calcul.nbCaptures < maxCaps) return false;
        return true;
    }

    return estDeplacementSimpleValide(m_snapshot.plateau, m_snapshot.trait, coup.origine, coup.destination);
}

bool Partie::appliquerCoup(const Coup& coup) {
    if (!estCoupLegal(coup)) return false;

    const Couleur joueur = m_snapshot.trait;
    Piece piece = m_snapshot.plateau[coup.origine.ligne][coup.origine.colonne];

    // Les prises se calculent tant que la piece est encore sur sa case.
    Coup recalcule{};
    const bool aCapture = trouverMeilleurCoup(joueur, coup.origine, coup.destination, recalcule);
    m_snapshot.plateau[coup.origine.ligne][coup.origine.colonne] = Piece{};

    if (aCapture && recalcule.nbCaptures > 0) {
        for (i32 i = 0; i < recalcule.nbCaptures; ++i) {
            const Case cap = recalcule.captures[i];
            if (dansGrille(cap.ligne, cap.colonne) && m_snapshot.plateau[cap.ligne][cap.colonne].couleur == adversaireDe(joueur)) {
                m_snapshot.plateau[cap.ligne][cap.colonne] = Piece{};
                if (joueur == Couleur::Blanc) ++m_snapshot.scoreBlanc;
                else ++m_snapshot.scoreNoir;
                pousserEvenement(TypeEvenement::CaptureUnitaire, joueur, coup.origine, cap);
            }
        }
    }

    bool promu = false;
    if (piece.type == TypePiece::Pion) {
        if ((piece.couleur == Couleur::Blanc && coup.destination.ligne == 0) ||
            (piece.couleur == Couleur::Noir && coup.destination.ligne == 9)) {
            piece.type = TypePiece::Dame;
            promu = true;
        }
    }

    m_snapshot.plateau[coup.destination.ligne][coup.destination.colonne] = piece;
    pousserEvenement(TypeEvenement::CoupJoue, joueur, coup.origine, coup.destination);

    if (promu) {
        pousserEvenement(TypeEvenement::PromotionDame, joueur, coup.destination, coup.destination);
    }

    m_snapshot.trait = adversaireDe(joueur);
    ++m_snapshot.numeroTour;
    pousserEvenement(TypeEvenement::ChangementTour, m_snapshot.trait, {}, {});

    verifierFinDePartie();
    return true;
}

void Partie::chargerSnapshot(const SnapshotPartie& snap) {
    m_snapshot = snap;
    m_nbEvenements = 0;
}

void Partie::pousserEvenement(TypeEvenement type, Couleur joueur, Case a, Case b) {
    if (m_nbEvenements >= MAX_EVENEMENTS) return;
    m_evenements[m_nbEvenements++] = EvenementRegles{type, joueur, a, b, ++m_sequenceEvent};
}

} // namespace dames::regles