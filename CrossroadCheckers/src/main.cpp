#include "NKWindow/NKMain.h"
#include "NKCanvas/App/NkCanvasGuiApp.h"
#include "regles/EtatAffichage.hpp"
#include "ecran/ui/ControleurHud.hpp"
#include "sauvegarde/FilSauvegarde.hpp"
#include "son/GestionnaireAudio.hpp"
#include "Menu.hpp"
#include "PleinEcran.hpp"
#include "NKGui/Widgets/NkGuiWidgets.h"

#include "NKContainers/String/NkFormat.h"
#include "NKTime/NkChrono.h"

#ifndef NK_MESURE_FPS
#define NK_MESURE_FPS 1
#endif

#if defined(_WIN32)
extern "C" __declspec(dllimport) unsigned short __stdcall GetUserDefaultUILanguage();
#endif
// Langue de Windows : 1 = francais, 2 = anglais.
static int langueDuSysteme() {
#if defined(_WIN32)
    return (GetUserDefaultUILanguage() & 0x3FF) == 0x0C ? 1 : 2;
#else
    return 1;
#endif
}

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
    friend struct dames::menu::Menu;  // il televerse ses images et ses polices
protected:
    bool OnGuiInit() override {
        m_partie.reinitialiser();
        m_hud.ouvrirEcran(dames::ecran::ui::EcranActif::PartieEnCours);
        reprendreOuCommencer();
        m_audio.initialiser(dames::sauvegarde::dossierParDefaut());
        m_hud.definirAudio(m_audio.reglages().volumeEffets, m_audio.reglages().coupe);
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
        m_menu.dt = deltaTime;
        m_menu.temps += deltaTime;
        // Les pendules ne tournent que sur l'ecran de jeu.
        if (!m_auMenu) m_partie.avancerTemps(static_cast<double>(deltaTime));
        // Les evenements de la logique declenchent les bruitages.
        for (int i = 0; i < m_partie.nombreEvenements(); ++i) {
            m_audio.traiterEvenement(m_partie.evenement(i));
        }
        m_partie.effacerEvenements();
        m_audio.mettreAJour();
        sauvegarderSiBesoin(static_cast<double>(deltaTime));
        // Les reglages sont ecrits au plus une fois par seconde, pas a chaque pixel du curseur.
        m_depuisReglages += static_cast<double>(deltaTime);
        if (m_depuisReglages >= PERIODE_SAUVEGARDE_S) {
            m_audio.sauvegarderSiModifie();
            m_depuisReglages = 0.0;
        }
        const auto snap = dames::regles::extraireHudSnapshot(m_partie, m_coupInvalide);
        m_hud.synchroniserPartie(snap, m_modeSpectateur);
    }

    void OnShutdown() override {
        // Fermeture normale : la position exacte est ecrite avant de sortir.
        m_filSauvegarde.deposer(m_partie.snapshot());
        m_filSauvegarde.arreter();
        m_audio.arreter();
    }

    // Echap : revient au menu, ou ferme les reglages.
    bool OnKeyPress(const nkentseu::NkKeyPressEvent &event) override {
        if (event.GetKey() == nkentseu::NkKey::NK_F11) {
            basculerPleinEcran(!m_audio.reglages().pleinEcran);
            return true;
        }
        if (m_auMenu && m_menu.charge()) {
            using nkentseu::NkKey;
            const auto t = event.GetKey();
            if (t == NkKey::NK_UP) { m_menu.fleche(-1); return true; }
            if (t == NkKey::NK_DOWN) { m_menu.fleche(1); return true; }
            if (t == NkKey::NK_LEFT) { m_menu.lateral = -1; return true; }
            if (t == NkKey::NK_RIGHT) { m_menu.lateral = 1; return true; }
            if (t == NkKey::NK_ENTER || t == NkKey::NK_SPACE) { m_menu.valider = true; return true; }
        }
        if (event.GetKey() != nkentseu::NkKey::NK_ESCAPE) return false;
        if (m_auMenu) m_menu.reglages = m_menu.confirmer = false;
        m_auMenu = true;
        m_audio.musiqueMenu(true);
        return true;
    }

    void basculerPleinEcran(bool actif) {
        dames::fenetre::pleinEcran(actif);
        m_audio.definirPleinEcran(actif);
    }

    void dessinerMenu(nkentseu::nkgui::NkGuiDrawList &dl) {
        const float w = LargeurLogique(), h = HauteurLogique();
        // Au premier affichage la fenetre existe : on la prepare.
        if (!m_fenetrePrete) {
            dames::fenetre::preparer();
            dames::fenetre::pleinEcran(m_audio.reglages().pleinEcran);
            m_fenetrePrete = true;
        }
        if (m_menu.etape < dames::menu::Menu::NB_ETAPES && m_menu.temps > 0.1f) {
            if (m_menu.etape == dames::menu::Menu::NB_ETAPES - 1) {
                m_audio.chargerSons("ressources/sons");
                m_audio.musiqueMenu(true);
                ++m_menu.etape;
            } else {
                m_menu.chargerEtape(*this, fminf(w / 1440.0f, h / 900.0f));
            }
        }
        const auto &p = m_partie.snapshot();
        const bool peutReprendre = p.numeroTour > 0 && p.etat == dames::regles::EtatPartie::EnCours;
        const auto &r = m_audio.reglages();
        dames::menu::Choix choix{r.volumeMusique, r.volumeEffets, r.coupe,
                                 r.langue != 0 ? r.langue : langueDuSysteme(), r.pleinEcran};
        const dames::menu::Choix avant = choix;
        const auto action = m_menu.dessiner(dl, w, h, peutReprendre, choix);
        if (choix.musique != avant.musique) m_audio.definirVolumeMusique(choix.musique);
        if (choix.effets != avant.effets) m_audio.definirVolumeEffets(choix.effets);
        if (choix.coupe != avant.coupe) m_audio.definirCoupe(choix.coupe);
        if (choix.langue != avant.langue) m_audio.definirLangue(choix.langue);
        if (choix.pleinEcran != avant.pleinEcran) basculerPleinEcran(choix.pleinEcran);
        if (action == dames::menu::Action::NouvellePartie) m_partie.reinitialiser();
        if (action == dames::menu::Action::NouvellePartie || action == dames::menu::Action::Reprendre) {
            m_auMenu = false;
            m_menu.reglages = m_menu.jouerOuvert = false;
            m_audio.musiqueMenu(false);
        }
        if (action == dames::menu::Action::Quitter) Quit();
    }

    void OnDraw(nkentseu::nkgui::NkGuiDrawList &dl) override {
        if (m_auMenu) {
            dessinerMenu(dl);
            return;
        }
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

        // NkSPrintf comprend les formats %s et %d ; NkString::Fmt ne les remplace pas.
        char ligneEcran[192];
        NkSPrintf(ligneEcran, "Ecran : %s%s",
                                            nomEcran(modele.ecran),
                                            modele.modeSpectateur ? " [Spectateur]" : "");
        NkCanvasGuiApp::Text(dl, FontBody(), x, y, ligneEcran, colBody);
        y += hBody + 4.0f;

        char ligneTour[192];
        NkSPrintf(ligneTour, "Tour #%d | Trait : %s | Etat : %s",
                                           p.numeroTour, nomCouleur(p.trait), nomEtat(p.etat));
        NkCanvasGuiApp::Text(dl, FontBody(), x, y, ligneTour, colBody);
        y += hBody + 4.0f;

        char lignePendule[192];
        NkSPrintf(lignePendule, "Pendules (%s) : Blanc %.1fs | Noir %.1fs",
                                              p.penduleActive ? "active" : "pause",
                                              p.tempsRestantBlanc, p.tempsRestantNoir);
        NkCanvasGuiApp::Text(dl, FontBody(), x, y, lignePendule, colBody);
        y += hBody + 4.0f;

        char ligneAudio[192];
        NkSPrintf(ligneAudio, "Audio : %s (%.0f%%) | Evenements : %d",
                                            modele.sonCoupe ? "Muet" : "Actif",
                                            modele.volumeGeneral * 100.0f, p.nbEvenements);
        NkCanvasGuiApp::Text(dl, FontSmall(), x, y, ligneAudio, colSmall);
        y += hSmall + 6.0f;

        char ligneStatut[192];
        NkSPrintf(ligneStatut, "Statut : %s%s",
                                             modele.messageStatut ? modele.messageStatut : "",
                                             p.coupEnCoursInvalide ? "  [Coup invalide]" : "");
        NkCanvasGuiApp::Text(dl, FontBody(), x, y, ligneStatut,
                             p.coupEnCoursInvalide ? colAlert : colBody);

#if NK_MESURE_FPS
        y += hBody + 10.0f;
        const double moyMs = (m_nbFramesMesurees > 0)
            ? (m_sommeMs / static_cast<double>(m_nbFramesMesurees))
            : 0.0;
        char ligneMesure[192];
        NkSPrintf(ligneMesure, "Mesure Release (N=%llu) : moy %.2f ms | pire %.2f ms",
            static_cast<unsigned long long>(m_nbFramesMesurees),
            moyMs, m_maxMs);
        NkCanvasGuiApp::Text(dl, FontSmall(), x, y, ligneMesure, colSmall);

        y += hSmall + 6.0f;
        const auto bilan = m_filSauvegarde.bilan();
        char ligne[192];
        NkSPrintf(ligne, "Sauvegarde : %u ecrites, %u echecs | pire ecriture %.2f ms (fil) | pire depot %.3f ms (image)",
                  bilan.ecritures, bilan.echecs, bilan.pireEcritureMs, m_pireDepotMs);
        NkCanvasGuiApp::Text(dl, FontSmall(), x, y, ligne, colSmall);
#endif

        dessinerReglagesSon(x, y + hSmall + 16.0f);
        dessinerEssaiSons(x + 440.0f, y + hSmall + 16.0f);
    }

private:
    // Au plus une seconde de pendule perdue si le jeu est tue.
    static constexpr double PERIODE_SAUVEGARDE_S = 1.0;

    // La coquille ne transmet pas la souris aux widgets NKGui : on le fait ici.
    bool OnPointer(const nkentseu::NkPointer &pointer) override {
        using nkentseu::NkPointerPhase;
        auto &entree = Gui().input;
        entree.mousePos = {pointer.x / EchelleRendu(), pointer.y / EchelleRendu()};
        m_menu.bouge = true;
        m_menu.mx = entree.mousePos.x;
        m_menu.my = entree.mousePos.y;
        if (pointer.phase == NkPointerPhase::NK_POINTER_DOWN) m_menu.clic = m_menu.appuye = true;
        if (pointer.phase == NkPointerPhase::NK_POINTER_UP || pointer.phase == NkPointerPhase::NK_POINTER_CANCEL)
            m_menu.appuye = false;
        if (pointer.phase == NkPointerPhase::NK_POINTER_DOWN) {
            entree.AddMouseButtonEvent(0, true);
        } else if (pointer.phase == NkPointerPhase::NK_POINTER_UP ||
                   pointer.phase == NkPointerPhase::NK_POINTER_CANCEL) {
            entree.AddMouseButtonEvent(0, false);
        }
        return false;
    }

    // Essai des bruitages tant que le plateau n'est pas jouable.
    void dessinerEssaiSons(float x, float y) {
        namespace gui = nkentseu::nkgui;
        using dames::son::EffetAudio;
        if (!gui::BeginPanel(Gui(), "Essai des sons", gui::NkRect{x, y, 260.0f, 250.0f})) return;
        if (gui::Button(Gui(), "Deplacement")) m_audio.jouerEffet(EffetAudio::Deplacement);
        if (gui::Button(Gui(), "Capture")) m_audio.jouerEffet(EffetAudio::Capture);
        if (gui::Button(Gui(), "Promotion")) m_audio.jouerEffet(EffetAudio::Promotion);
        if (gui::Button(Gui(), "Fin de partie")) m_audio.jouerEffet(EffetAudio::FinPartie);
        if (gui::Button(Gui(), "Coup refuse")) m_audio.jouerEffet(EffetAudio::CoupRefuse);
        gui::EndPanel(Gui());
    }

    void dessinerReglagesSon(float x, float y) {
        namespace gui = nkentseu::nkgui;
        if (!gui::BeginPanel(Gui(), "Reglages du son", gui::NkRect{x, y, 420.0f, 180.0f})) return;
        float musique = m_audio.reglages().volumeMusique;
        float effets = m_audio.reglages().volumeEffets;
        bool coupe = m_audio.reglages().coupe;
        if (gui::SliderFloat(Gui(), "Musique", musique, 0.0f, 1.0f)) m_audio.definirVolumeMusique(musique);
        if (gui::SliderFloat(Gui(), "Effets", effets, 0.0f, 1.0f)) m_audio.definirVolumeEffets(effets);
        if (gui::Checkbox(Gui(), "Couper le son", coupe)) m_audio.definirCoupe(coupe);
        gui::EndPanel(Gui());
        m_hud.definirAudio(m_audio.reglages().volumeEffets, m_audio.reglages().coupe);
    }

    void reprendreOuCommencer() {
        using dames::sauvegarde::Lecture;
        const nkentseu::NkPath dossier = dames::sauvegarde::dossierParDefaut();
        dames::regles::SnapshotPartie snap;
        nkentseu::uint32 sequence = 0;
        // Lue une seule fois, avant la premiere image : rien ne peut se figer.
        const Lecture lecture = dames::sauvegarde::lire(dossier, snap, sequence);

        const char *message = "Nouvelle partie";
        if (lecture == Lecture::Ok && snap.etat == dames::regles::EtatPartie::EnCours) {
            m_partie.chargerSnapshot(snap);
            message = "Partie reprise";
        } else if (lecture == Lecture::Abimee) {
            message = "Sauvegarde illisible : nouvelle partie";
        } else if (lecture == Lecture::VersionInconnue) {
            // On n'ecrit rien, pour ne pas ecraser la partie d'un jeu plus recent.
            m_hud.definirMessage("Sauvegarde d'une version plus recente : partie non enregistree");
            return;
        }
        if (!m_filSauvegarde.demarrer(dossier, sequence)) {
            message = "Sauvegarde impossible : partie non enregistree";
        }
        m_hud.definirMessage(message);
        m_dernierTour = m_partie.snapshot().numeroTour;
    }

    // Une sauvegarde a chaque coup, a la fin de partie, et chaque seconde pour la pendule.
    void sauvegarderSiBesoin(double dtSecondes) {
        const auto &snap = m_partie.snapshot();
        m_depuisSauvegarde += dtSecondes;
        const bool change = snap.numeroTour != m_dernierTour || snap.etat != m_dernierEtat;
        const bool periode = snap.etat == dames::regles::EtatPartie::EnCours
                          && m_depuisSauvegarde >= PERIODE_SAUVEGARDE_S;
        if (!change && !periode) return;

        const nkentseu::NkChrono chrono;
        m_filSauvegarde.deposer(snap);
        const double ms = chrono.Elapsed().ToMilliseconds();
        if (ms > m_pireDepotMs) m_pireDepotMs = ms;

        m_depuisSauvegarde = 0.0;
        m_dernierTour = snap.numeroTour;
        m_dernierEtat = snap.etat;
    }

    dames::sauvegarde::FilSauvegarde m_filSauvegarde{};
    dames::son::GestionnaireAudio m_audio{};
    dames::menu::Menu m_menu{};
    bool m_auMenu = true;
    bool m_fenetrePrete = false;
    double m_depuisReglages = 0.0;
    double m_depuisSauvegarde = 0.0;
    double m_pireDepotMs = 0.0;
    int m_dernierTour = 0;
    dames::regles::EtatPartie m_dernierEtat = dames::regles::EtatPartie::EnCours;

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