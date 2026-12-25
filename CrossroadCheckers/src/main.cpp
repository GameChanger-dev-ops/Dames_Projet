#include "NKWindow/NKMain.h"
#include "NKCanvas/App/NkCanvasGuiApp.h"
#include "regles/EtatAffichage.hpp"
#include "ecran/ui/ControleurHud.hpp"

#ifndef NK_MESURE_FPS
#define NK_MESURE_FPS 1
#endif

namespace {

const char *nomCouleur(dames::regles::Couleur c) noexcept {
    switch (c) {
        case dames::regles::Couleur::Blanc: return "Blanc";
        case dames::regles::Couleur::Noir:  return "Noir";
        default:                            return "Aucun";
    }
}

const char *nomEtat(dames::regles::EtatPartie e) noexcept {
    switch (e) {
        case dames::regles::EtatPartie::EnCours:       return "En cours";
        case dames::regles::EtatPartie::VictoireBlanc: return "Victoire Blanc";
        case dames::regles::EtatPartie::VictoireNoir:  return "Victoire Noir";
        case dames::regles::EtatPartie::Nulle:         return "Nulle";
        default:                                       return "Inconnu";
    }
}

const char *nomEcran(dames::ecran::ui::EcranActif e) noexcept {
    using dames::ecran::ui::EcranActif;
    switch (e) {
        case EcranActif::Accueil:       return "Accueil";
        case EcranActif::SalonReseau:   return "Salon reseau";
        case EcranActif::PartieEnCours: return "Partie en cours";
        case EcranActif::ReglagesAudio: return "Reglages audio";
        case EcranActif::FinPartie:     return "Fin de partie";
        default:                        return "HUD";
    }
}

class CrossroadApp final : public nkentseu::renderer::NkCanvasGuiApp {
protected:
    bool OnGuiInit() override {
        m_partie.reinitialiser();
        m_hud.ouvrirEcran(dames::ecran::ui::EcranActif::PartieEnCours);
        m_hud.definirMessage("Partie initialisee");
        const auto snap = dames::regles::extraireHudSnapshot(m_partie, false);
        m_hud.synchroniserPartie(snap, /*spectateur=*/false);
        return true;
    }

    void OnTick(nkentseu::float32 deltaTime) override {
#if NK_MESURE_FPS
        const double frameMs = static_cast<double>(deltaTime) * 1000.0;
        if (frameMs > 0.0) {
            ++m_nbFramesMesurees;
            m_sommeMs += frameMs;
            if (frameMs > m_maxMs) {
                m_maxMs = frameMs;
            }
        }
#endif
        m_partie.avancerTemps(static_cast<double>(deltaTime));
        const auto snap = dames::regles::extraireHudSnapshot(m_partie, m_coupInvalide);
        m_hud.synchroniserPartie(snap, m_modeSpectateur);
    }

    void OnDraw(nkentseu::nkgui::NkGuiDrawList &dl) override {
        using namespace nkentseu;
        using namespace nkentseu::renderer;
        const auto &modele = m_hud.modele();
        const auto &p = modele.partie;

        const nkgui::NkColor colTitle{245, 245, 250, 255};
        const nkgui::NkColor colBody{220, 224, 232, 255};
        const nkgui::NkColor colSmall{170, 178, 192, 255};
        const nkgui::NkColor colAlert{240, 110, 110, 255};

        const float32 x = 24.0f;
        float32 y = 24.0f;
        const float32 hTitle = NkCanvasGuiApp::LineH(FontTitle(), 24.0f);
        const float32 hBody  = NkCanvasGuiApp::LineH(FontBody(), 18.0f);
        const float32 hSmall = NkCanvasGuiApp::LineH(FontSmall(), 14.0f);

        NkCanvasGuiApp::Text(dl, FontTitle(), x, y, "Crossroad Checkers - HUD", colTitle);
        y += hTitle + 8.0f;

        // Remplace std::snprintf par le formatage moteur (NkString / NkPrintf selon l'en-tete du kit)
        NkString ligneEcran = NkString::Fmt("Ecran : %s%s",
                                            nomEcran(modele.ecran),
                                            modele.modeSpectateur ? " [Spectateur]" : "");
        NkCanvasGuiApp::Text(dl, FontBody(), x, y, ligneEcran.CStr(), colBody);
        y += hBody + 4.0f;

        NkString ligneTour = NkString::Fmt("Tour #%d | Trait : %s | Etat : %s",
                                           p.numeroTour, nomCouleur(p.trait), nomEtat(p.etat));
        NkCanvasGuiApp::Text(dl, FontBody(), x, y, ligneTour.CStr(), colBody);
        y += hBody + 4.0f;

        NkString lignePendule = NkString::Fmt("Pendules (%s) : Blanc %.1fs | Noir %.1fs",
                                              p.penduleActive ? "active" : "pause",
                                              p.tempsRestantBlanc, p.tempsRestantNoir);
        NkCanvasGuiApp::Text(dl, FontBody(), x, y, lignePendule.CStr(), colBody);
        y += hBody + 4.0f;

        NkString ligneAudio = NkString::Fmt("Audio : %s (%.0f%%) | Evenements : %d",
                                            modele.sonCoupe ? "Muet" : "Actif",
                                            modele.volumeGeneral * 100.0f, p.nbEvenements);
        NkCanvasGuiApp::Text(dl, FontSmall(), x, y, ligneAudio.CStr(), colSmall);
        y += hSmall + 6.0f;

        NkString ligneStatut = NkString::Fmt("Statut : %s%s",
                                             modele.messageStatut ? modele.messageStatut : "",
                                             p.coupEnCoursInvalide ? "  [Coup invalide]" : "");
        NkCanvasGuiApp::Text(dl, FontBody(), x, y, ligneStatut.CStr(),
                             p.coupEnCoursInvalide ? colAlert : colBody);

#if NK_MESURE_FPS
        y += hBody + 10.0f;
        const double moyMs = (m_nbFramesMesurees > 0)
            ? (m_sommeMs / static_cast<double>(m_nbFramesMesurees))
            : 0.0;
        NkString ligneMesure = NkString::Fmt(
            "Mesure Release (N=%llu) : moy %.2f ms | pire %.2f ms",
            static_cast<unsigned long long>(m_nbFramesMesurees),
            moyMs, m_maxMs);
        NkCanvasGuiApp::Text(dl, FontSmall(), x, y, ligneMesure.CStr(), colSmall);
#endif
    }

private:
    dames::regles::Partie m_partie{};
    dames::ecran::ui::ControleurHud m_hud{};
    bool m_modeSpectateur = false;
    bool m_coupInvalide = false;

#if NK_MESURE_FPS
    unsigned long long m_nbFramesMesurees = 0;
    double m_sommeMs = 0.0;
    double m_maxMs = 0.0;
#endif
};

} // namespace

int nkmain(const nkentseu::NkEntryState &state) {
    return CrossroadApp::Run<CrossroadApp>(state);
}