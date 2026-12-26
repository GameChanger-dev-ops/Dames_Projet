#pragma once
// Ecran de partie : le damier de ecran/VueDamier.hpp, les clics et le panneau.
// Les regles decident seules de ce qui est permis.
#include "Menu.hpp"
#include "ecran/VueDamier.hpp"

namespace dames::menu {

enum class ActionJeu { Aucune, Refus, Rejouer, Menu };

struct Jeu {
    dames::regles::Case choisie{-1, -1};
    bool cibles[10][10]{};
    bool jouables[10][10]{};
    int tourCalcule = -1;
    int theme = 0;

    void oublier() {
        choisie = {-1, -1};
        tourCalcule = -1;
    }

    static bool legal(const dames::regles::Partie &p, int l, int c, int al, int ac) {
        dames::regles::Coup coup{};
        coup.origine = {l, c};
        coup.destination = {al, ac};
        return p.estCoupLegal(coup);
    }

    // Une fois par tour : quelles pieces peuvent jouer (la prise est obligatoire).
    void calculerJouables(const dames::regles::Partie &p) {
        for (int l = 0; l < 10; ++l) {
            for (int c = 0; c < 10; ++c) {
                jouables[l][c] = false;
                if (p.snapshot().plateau[l][c].couleur != p.snapshot().trait) continue;
                for (int al = 0; al < 10 && !jouables[l][c]; ++al)
                    for (int ac = (al + 1) % 2; ac < 10 && !jouables[l][c]; ac += 2)
                        jouables[l][c] = legal(p, l, c, al, ac);
            }
        }
    }

    static bool bouton(gui::NkGuiDrawList &dl, gui::NkGuiFont *f, const gui::NkRect &r, const char *nom,
                       float32 mx, float32 my, bool clic) {
        const bool dessus = mx >= r.x && mx <= r.x + r.w && my >= r.y && my <= r.y + r.h;
        dl.AddRectFilled(r, dessus ? teinte(245, 133, 63) : teinte(107, 74, 86), r.h * 0.5f);
        if (!dessus) dl.AddRectFilled(gui::NkRect{r.x + 2, r.y + 2, r.w - 4, r.h - 4}, teinte(34, 26, 33), r.h * 0.5f - 2);
        nkentseu::renderer::NkTexte(dl, f, r.x + 20, r.y + 10, nom, teinte(255, 248, 236));
        return dessus && clic;
    }

    ActionJeu dessiner(gui::NkGuiDrawList &dl, float32 w, float32 h, dames::regles::Partie &partie,
                       gui::NkGuiFont *grand, gui::NkGuiFont *normal, float32 mx, float32 my, bool clic, bool en) {
        using dames::regles::EtatPartie;
        const auto tr = [en](const char *fr, const char *an) { return en ? an : fr; };
        ActionJeu action = ActionJeu::Aucune;
        dl.AddRectFilled(gui::NkRect{0, 0, w, h}, teinte(24, 17, 25));

        const float32 panneau = 280.0f;
        const float32 cote = fmaxf(200.0f, fminf(h - 32.0f, w - panneau - 48.0f));
        const gui::NkRect zone{16.0f, (h - cote) * 0.5f, cote, cote};
        const auto &etat = partie.snapshot();
        const bool enCours = etat.etat == EtatPartie::EnCours;

        if (tourCalcule != etat.numeroTour) {
            calculerJouables(partie);
            tourCalcule = etat.numeroTour;
            choisie = {-1, -1};
        }

        const auto g = dames::ecran::calculerGeometrie(zone);
        if (clic && enCours && mx >= g.cases.x && my >= g.cases.y && mx < g.cases.x + g.cases.w && my < g.cases.y + g.cases.h) {
            const int l = static_cast<int>((my - g.cases.y) / g.taille);
            const int c = static_cast<int>((mx - g.cases.x) / g.taille);
            if (choisie.ligne >= 0 && cibles[l][c]) {
                dames::regles::Coup coup{};
                coup.origine = choisie;
                coup.destination = {l, c};
                if (!partie.appliquerCoup(coup)) action = ActionJeu::Refus;
                choisie = {-1, -1};
            } else if (etat.plateau[l][c].couleur == etat.trait && jouables[l][c]) {
                choisie = {l, c};
                for (int al = 0; al < 10; ++al)
                    for (int ac = 0; ac < 10; ++ac) cibles[al][ac] = legal(partie, l, c, al, ac);
            } else {
                action = ActionJeu::Refus;
                choisie = {-1, -1};
            }
        }

        dames::ecran::dessinerPlateau(dl, zone, partie.snapshot(), dames::ecran::THEMES[theme]);
        for (int l = 0; l < 10; ++l) {
            for (int c = 0; c < 10; ++c) {
                const auto r = dames::ecran::rectCase(g, l, c);
                const float32 cx = r.x + r.w * 0.5f, cy = r.y + r.h * 0.5f;
                if (enCours && choisie.ligne < 0 && jouables[l][c])
                    dl.AddCircleFilled({cx, cy}, r.w * 0.08f, teinte(255, 154, 74));
                if (choisie.ligne == l && choisie.colonne == c)
                    dl.AddRectFilled(r, teinte(255, 214, 90, 0.35f));
                if (choisie.ligne >= 0 && cibles[l][c])
                    dl.AddCircleFilled({cx, cy}, r.w * 0.18f, teinte(255, 154, 74, 0.85f));
            }
        }

        const float32 x = zone.x + cote + 24.0f;
        char ligne[96];
        const bool blanc = etat.trait == dames::regles::Couleur::Blanc;
        nkentseu::renderer::NkTexte(dl, grand, x, 30, blanc ? tr("Aux blancs", "White to play") : tr("Aux noirs", "Black to play"), teinte(255, 154, 74));
        const int b = static_cast<int>(etat.pendule.tempsRestantBlanc), n = static_cast<int>(etat.pendule.tempsRestantNoir);
        nkentseu::NkSPrintf(ligne, "%s  %d:%02d", tr("Blancs", "White"), b / 60, b % 60);
        nkentseu::renderer::NkTexte(dl, normal, x, 90, ligne, teinte(255, 241, 218));
        nkentseu::NkSPrintf(ligne, "%s  %d:%02d", tr("Noirs", "Black"), n / 60, n % 60);
        nkentseu::renderer::NkTexte(dl, normal, x, 122, ligne, teinte(255, 241, 218));
        if (bouton(dl, normal, {x, 180, 220, 44}, tr("Changer le th\xC3\xA8me", "Change theme"), mx, my, clic))
            theme = (theme + 1) % dames::ecran::NB_THEMES;
        if (bouton(dl, normal, {x, 234, 220, 44}, "Menu", mx, my, clic)) action = ActionJeu::Menu;

        if (!enCours) {
            dl.AddRectFilled(zone, teinte(12, 8, 14, 0.75f));
            const float32 ox = zone.x + cote * 0.5f - 150.0f, oy = zone.y + cote * 0.4f;
            const char *fin = etat.etat == EtatPartie::VictoireBlanc ? tr("Les blancs gagnent !", "White wins!")
                            : etat.etat == EtatPartie::VictoireNoir  ? tr("Les noirs gagnent !", "Black wins!")
                                                                     : tr("Partie nulle", "Draw");
            nkentseu::renderer::NkTexte(dl, grand, ox, oy, fin, teinte(255, 241, 218));
            if (bouton(dl, normal, {ox, oy + 60, 140, 44}, tr("Rejouer", "Play again"), mx, my, clic)) action = ActionJeu::Rejouer;
            if (bouton(dl, normal, {ox + 156, oy + 60, 140, 44}, "Menu", mx, my, clic)) action = ActionJeu::Menu;
        }
        return action;
    }
};

} // namespace dames::menu
