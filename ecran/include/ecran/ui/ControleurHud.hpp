#pragma once

#include "regles/EtatAffichage.hpp"

namespace dames::ecran::ui {

enum class EcranActif {
    Accueil,
    SalonReseau,
    PartieEnCours,
    ReglagesAudio,
    FinPartie
};

struct ModeleHud {
    EcranActif ecran = EcranActif::Accueil;
    bool modeSpectateur = false;
    bool sonCoupe = false;
    float volumeGeneral = 0.8f;
    dames::regles::HudSnapshot partie{};
    const char* messageStatut = "Pret";
};

class ControleurHud {
public:
    void ouvrirEcran(EcranActif cible);
    void synchroniserPartie(const dames::regles::HudSnapshot& snap, bool spectateur);
    void definirMessage(const char* message);
    void definirAudio(float volume, bool coupe);
    const ModeleHud& modele() const { return m_modele; }

private:
    ModeleHud m_modele{};
};

} // namespace dames::ecran::ui