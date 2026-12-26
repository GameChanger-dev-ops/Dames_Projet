#pragma once

#include "NKAudio/NkAudio.h"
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

    // Demarre NKAudio et charge les fichiers de `dossier`. Sans carte son ou sans
    // fichiers, le jeu continue en silence.
    bool chargerSons(const char* dossier);
    // A appeler a chaque image : enchaine les deux musiques de partie.
    void mettreAJour();
    // Musique du menu (menu.ogg) ou les deux pistes de partie.
    void musiqueMenu(bool auMenu);
    void definirPleinEcran(bool actif) {
        m_reglages.pleinEcran = actif;
        m_modifie = true;
    }
    void definirLangue(int langue) {
        m_reglages.langue = langue;
        m_modifie = true;
    }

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
    static constexpr int NB_EFFETS = 5;
    static constexpr int NB_VARIANTES = 4;
    static constexpr int NB_MUSIQUES = 2;

    void lancerPiste();

    static EffetAudio mapperEvenement(TypeEvenement type);
    void appliquerVolumes();

    ReglagesAudio m_reglages{};
    EffetAudio m_dernierEffet = EffetAudio::Aucun;
    bool m_initialise = false;
    bool m_musiqueActive = false;
    nkentseu::NkPath m_dossier;
    bool m_modifie = false;

    bool m_moteurPret = false;
    nkentseu::audio::AudioSample m_effets[NB_EFFETS][NB_VARIANTES]{};
    int m_nbVariantes[NB_EFFETS]{};
    int m_derniereVariante[NB_EFFETS] = {-1, -1, -1, -1, -1};
    unsigned int m_graine = 0x2053u;
    nkentseu::audio::AudioSample m_musiques[NB_MUSIQUES]{};
    nkentseu::audio::AudioHandle m_voixMusique{};
    int m_piste = 0;
    nkentseu::audio::AudioHandle m_voixSortante{};
    nkentseu::audio::AudioSample m_menu{};
    bool m_auMenu = false;
};

} // namespace dames::son