#pragma once

namespace dames::regles {

using i32 = int;

enum class Couleur {
    Vide,
    Blanc,
    Noir
};

enum class TypePiece {
    Aucune,
    Pion,
    Dame
};

enum class EtatPartie {
    EnCours,
    VictoireBlanc,
    VictoireNoir,
    Nulle
};

enum class TypeEvenement {
    CoupJoue,
    CaptureUnitaire,
    PromotionDame,
    ChangementTour,
    FinPartie
};

struct Case {
    i32 ligne = -1;
    i32 colonne = -1;
};

struct Piece {
    Couleur couleur = Couleur::Vide;
    TypePiece type = TypePiece::Aucune;
};

struct Pendule {
    double tempsRestantBlanc = 300.0;
    double tempsRestantNoir = 300.0;
    bool active = false;
};

struct SnapshotPartie {
    Piece plateau[10][10]{};
    Couleur trait = Couleur::Blanc;
    EtatPartie etat = EtatPartie::EnCours;
    i32 numeroTour = 0;
    i32 scoreBlanc = 0;
    i32 scoreNoir = 0;
    Pendule pendule{};
};

struct Coup {
    Case origine{};
    Case destination{};
    Case captures[20]{};
    i32 nbCaptures = 0;
    bool rafleMaximale = false;
};

struct EvenementRegles {
    TypeEvenement type = TypeEvenement::CoupJoue;
    Couleur joueur = Couleur::Vide;
    Case origine{};
    Case cible{};
    i32 sequence = 0;
};

class Partie {
public:
    static constexpr double PAS_FIXE_SECONDES = 1.0 / 60.0;
    static constexpr i32 MAX_EVENEMENTS = 128;

    Partie();

    void reinitialiser();
    void avancerTemps(double dtSecondes);
    bool estCoupLegal(const Coup& coup) const;
    bool appliquerCoup(const Coup& coup);
    void chargerSnapshot(const SnapshotPartie& snap);
    void effacerEvenements() { m_nbEvenements = 0; }

    const SnapshotPartie& snapshot() const { return m_snapshot; }
    i32 nombreEvenements() const { return m_nbEvenements; }
    // i de 0 a nombreEvenements() - 1.
    const EvenementRegles& evenement(i32 i) const { return m_evenements[i]; }

private:
    void initialiserPlateauStandard();
    void pasFixe();
    void pousserEvenement(TypeEvenement type, Couleur joueur, Case a, Case b);
    i32 maxCapturesDisponibles(Couleur joueur) const;
    bool trouverMeilleurCoup(Couleur joueur, Case origine, Case destination, Coup& outCoup) const;
    bool joueurACoupLegal(Couleur joueur) const;
    i32 compterPieces(Couleur joueur) const;
    void verifierFinDePartie();

    SnapshotPartie m_snapshot{};
    double m_accumulateur = 0.0;
    EvenementRegles m_evenements[MAX_EVENEMENTS]{};
    i32 m_nbEvenements = 0;
    i32 m_sequenceEvent = 0;
};

} // namespace dames::regles