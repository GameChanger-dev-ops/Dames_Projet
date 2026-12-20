#pragma once

namespace dames::regles {

using u8  = unsigned char;
using u32 = unsigned int;
using i32 = int;

enum class Couleur : u8 { Vide = 0, Blanc = 1, Noir = 2 };
enum class TypePiece : u8 { Aucune = 0, Pion = 1, Dame = 2 };

struct Case {
    i32 ligne = -1;   // 0..9
    i32 colonne = -1; // 0..9
};

struct Piece {
    Couleur couleur = Couleur::Vide;
    TypePiece type = TypePiece::Aucune;
};

struct Coup {
    Case origine;
    Case destination;
    Case captures[20];
    i32 nbCaptures = 0;
    bool promotion = false;
};

enum class TypeEvenement : u8 {
    CoupJoue,
    CaptureUnitaire,
    PromotionDame,
    ChangementTour,
    FinPartie
};

struct EvenementRegles {
    TypeEvenement type = TypeEvenement::CoupJoue;
    Couleur joueur = Couleur::Blanc;
    Case caseA;
    Case caseB;
    u32 sequence = 0;
};

struct Pendule {
    double tempsRestantBlanc = 600.0;
    double tempsRestantNoir = 600.0;
    bool active = false;
};

enum class EtatPartie : u8 {
    EnCours,
    VictoireBlanc,
    VictoireNoir,
    Nulle
};

struct SnapshotPartie {
    u32 versionFormat = 1;
    u32 numeroTour = 0;
    Couleur trait = Couleur::Blanc;
    EtatPartie etat = EtatPartie::EnCours;
    Pendule pendule;
    Piece plateau[10][10];
};

} // namespace dames::regles