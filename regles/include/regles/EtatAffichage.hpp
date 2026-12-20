#pragma once

#include "regles/Partie.hpp"

namespace dames::regles {

struct HudSnapshot {
    Couleur trait = Couleur::Blanc;
    EtatPartie etat = EtatPartie::EnCours;
    i32 numeroTour = 0;
    double tempsRestantBlanc = 0.0;
    double tempsRestantNoir = 0.0;
    bool penduleActive = false;
    i32 nbEvenements = 0;
    bool coupEnCoursInvalide = false;
};

inline HudSnapshot extraireHudSnapshot(const Partie& partie, bool coupInvalide = false) {
    const SnapshotPartie& snap = partie.snapshot();
    HudSnapshot hud{};
    hud.trait = snap.trait;
    hud.etat = snap.etat;
    hud.numeroTour = snap.numeroTour;
    hud.tempsRestantBlanc = snap.pendule.tempsRestantBlanc;
    hud.tempsRestantNoir = snap.pendule.tempsRestantNoir;
    hud.penduleActive = snap.pendule.active;
    hud.nbEvenements = partie.nombreEvenements();
    hud.coupEnCoursInvalide = coupInvalide;
    return hud;
}

} // namespace dames::regles