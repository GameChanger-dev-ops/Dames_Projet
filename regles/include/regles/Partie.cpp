#include "regles/Partie.hpp"

namespace dames::regles {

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

bool Partie::estCoupLegal(const Coup& coup) const {
    if (m_snapshot.etat != EtatPartie::EnCours) return false;
    if (coup.origine.ligne < 0 || coup.origine.ligne >= 10) return false;
    if (coup.origine.colonne < 0 || coup.origine.colonne >= 10) return false;
    if (coup.destination.ligne < 0 || coup.destination.ligne >= 10) return false;
    if (coup.destination.colonne < 0 || coup.destination.colonne >= 10) return false;

    const Piece& p = m_snapshot.plateau[coup.origine.ligne][coup.origine.colonne];
    if (p.couleur != m_snapshot.trait || p.type == TypePiece::Aucune) return false;
    if (m_snapshot.plateau[coup.destination.ligne][coup.destination.colonne].couleur != Couleur::Vide) return false;

    // TODO: valider diagonale, capture obligatoire et rafle maximale (10x10)
    return true;
}

bool Partie::appliquerCoup(const Coup& coup) {
    if (!estCoupLegal(coup)) return false;

    Piece piece = m_snapshot.plateau[coup.origine.ligne][coup.origine.colonne];
    m_snapshot.plateau[coup.origine.ligne][coup.origine.colonne] = Piece{};

    for (i32 i = 0; i < coup.nbCaptures; ++i) {
        const Case cap = coup.captures[i];
        if (cap.ligne >= 0 && cap.ligne < 10 && cap.colonne >= 0 && cap.colonne < 10) {
            m_snapshot.plateau[cap.ligne][cap.colonne] = Piece{};
            pousserEvenement(TypeEvenement::CaptureUnitaire, m_snapshot.trait, coup.origine, cap);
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
    pousserEvenement(TypeEvenement::CoupJoue, m_snapshot.trait, coup.origine, coup.destination);

    if (promu) {
        pousserEvenement(TypeEvenement::PromotionDame, m_snapshot.trait, coup.destination, coup.destination);
    }

    m_snapshot.trait = (m_snapshot.trait == Couleur::Blanc) ? Couleur::Noir : Couleur::Blanc;
    ++m_snapshot.numeroTour;
    pousserEvenement(TypeEvenement::ChangementTour, m_snapshot.trait, {}, {});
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