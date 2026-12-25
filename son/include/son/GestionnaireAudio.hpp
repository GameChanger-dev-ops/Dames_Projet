#pragma once

#include "regles/Partie.hpp"

namespace dames::son {

using dames::regles::EvenementRegles;
using dames::regles::TypeEvenement;

enum class EffetAudio {
    Aucun = 0,
    Deplacement,
    Capture,
    Promotion,
    FinPartie,
    CoupRefuse
};

struct ReglagesAudio {
    float volumeMusique = 0.6f;
    float volumeEffets = 0.8f;
    bool coupe = false;
};

class GestionnaireAudio {
public:
    GestionnaireAudio();

    bool initialiser(const char* cheminConfig = "ressources/audio.cfg");
    void arreter();

    void traiterEvenement(const EvenementRegles& ev);
    void jouerEffet(EffetAudio effet);
    void demarrerMusique();
    void arreterMusique();

    void definirVolumeMusique(float vol);
    void definirVolumeEffets(float vol);
    void definirCoupe(bool coupe);

    const ReglagesAudio& reglages() const { return m_reglages; }
    EffetAudio dernierEffet() const { return m_dernierEffet; }
    bool musiqueActive() const { return m_musiqueActive; }

    bool chargerReglages(const char* chemin);
    bool sauvegarderReglages(const char* chemin) const;

private:
    static EffetAudio mapperEvenement(TypeEvenement type);
    void appliquerVolumes();

    ReglagesAudio m_reglages{};
    EffetAudio m_dernierEffet = EffetAudio::Aucun;
    bool m_initialise = false;
    bool m_musiqueActive = false;
    char m_cheminConfig[260]{};
};

} // namespace dames::son