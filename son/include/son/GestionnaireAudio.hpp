#pragma once

#include "NKFileSystem/NkPath.h"
#include "regles/Partie.hpp"
#include "son/FormatReglages.hpp"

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

class GestionnaireAudio {
public:
    GestionnaireAudio();

    // `dossier` : la ou se trouve reglages.sav.
    bool initialiser(const nkentseu::NkPath& dossier);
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

    bool chargerReglages(const nkentseu::NkPath& dossier);
    bool sauvegarderReglages(const nkentseu::NkPath& dossier) const;
    // N'ecrit que si un reglage a change depuis la derniere ecriture.
    void sauvegarderSiModifie();

private:
    static EffetAudio mapperEvenement(TypeEvenement type);
    void appliquerVolumes();

    ReglagesAudio m_reglages{};
    EffetAudio m_dernierEffet = EffetAudio::Aucun;
    bool m_initialise = false;
    bool m_musiqueActive = false;
    nkentseu::NkPath m_dossier;
    bool m_modifie = false;
};

} // namespace dames::son