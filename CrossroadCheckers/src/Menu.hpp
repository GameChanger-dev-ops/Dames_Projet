#pragma once
// Ecran de chargement et menu principal. Positions en unites de la maquette
// Figma (1440 x 900), multipliees par l'echelle de la fenetre.
#include <math.h>
#include "NKCanvas/App/NkCanvasGuiApp.h"
#include "NKImage/Core/NkImage.h"

namespace dames::menu {

using nkentseu::float32;
namespace gui = nkentseu::nkgui;

enum class Action { Aucune, NouvellePartie, Reprendre, Quitter };

inline gui::NkColor teinte(int r, int v, int b, float32 a = 1.0f) {
    return gui::NkColor{static_cast<nkentseu::uint8>(r), static_cast<nkentseu::uint8>(v),
                        static_cast<nkentseu::uint8>(b), static_cast<nkentseu::uint8>(a * 255.0f)};
}
// Rapproche `v` de `cible`, a la meme vitesse quel que soit le nombre d'images par seconde.
inline float32 glisser(float32 v, float32 cible, float32 dt, float32 vitesse) {
    return v + (cible - v) * (1.0f - expf(-vitesse * dt));
}

// Reglages montres dans le panneau. langue : 1 = francais, 2 = anglais.
struct Choix {
    float32 musique, effets;
    bool coupe;
    int langue;
};

struct Menu {
    bool appuye = false, anglais = false;
    int curseur = 0;  // curseur en cours de glisser : 1 musique, 2 effets
    const char *tr(const char *fr, const char *en) const { return anglais ? en : fr; }

    bool dans(const gui::NkRect &r) const { return sx >= r.x && sx <= r.x + r.w && sy >= r.y && sy <= r.y + r.h; }

    void reglette(gui::NkGuiDrawList &dl, float32 s, float32 x, float32 y, const char *nom, float32 &v, int id) {
        const float32 px = x + 180 * s, l = 280 * s;
        if (clic && dans(gui::NkRect{px - 14 * s, y * s, l + 28 * s, 36 * s})) curseur = id;
        if (curseur == id) v = fminf(1.0f, fmaxf(0.0f, (sx - px) / l));
        ecrire(dl, texte, x, y * s, nom, teinte(255, 241, 218));
        dl.AddRectFilled(gui::NkRect{px, (y + 11) * s, l, 14 * s}, teinte(58, 44, 54), 7 * s);
        dl.AddRectFilled(gui::NkRect{px, (y + 11) * s, l * v, 14 * s}, teinte(245, 133, 63), 7 * s);
        dl.AddCircleFilled({px + l * v, (y + 18) * s}, 15 * s, teinte(255, 241, 218));
    }

    bool pastille(gui::NkGuiDrawList &dl, float32 s, const gui::NkRect &r, const char *nom, bool choisie) {
        dl.AddRectFilled(r, choisie || dans(r) ? teinte(245, 133, 63) : teinte(107, 74, 86), r.h * 0.5f);
        if (!choisie)
            dl.AddRectFilled(gui::NkRect{r.x + 3 * s, r.y + 3 * s, r.w - 6 * s, r.h - 6 * s}, teinte(34, 26, 33), r.h * 0.5f - 3 * s);
        ecrire(dl, texte, r.x + 24 * s, r.y + (r.h - 32 * s) * 0.5f, nom, teinte(255, 248, 236));
        return clic && dans(r);
    }

    void dessinerReglages(gui::NkGuiDrawList &dl, float32 w, float32 s, Choix &c) {
        if (!appuye) curseur = 0;
        if (panneau < 0.02f) return;
        const float32 gauche = w - 560 * s * panneau, x = gauche + 40 * s;
        dl.AddRectFilled(gui::NkRect{gauche, 250 * s, 600 * s, 500 * s}, teinte(24, 17, 25, 0.94f), 36 * s);
        ecrire(dl, texte, x, 280 * s, tr("R\xC3\xA9glages", "Settings"), teinte(255, 154, 74));
        reglette(dl, s, x, 350, tr("Musique", "Music"), c.musique, 1);
        reglette(dl, s, x, 420, tr("Effets", "Effects"), c.effets, 2);
        if (pastille(dl, s, {x, 490 * s, 300 * s, 50 * s}, c.coupe ? tr("Son coup\xC3\xA9", "Sound off") : tr("Son activ\xC3\xA9", "Sound on"), c.coupe))
            c.coupe = !c.coupe;
        ecrire(dl, texte, x, 575 * s, tr("Langue", "Language"), teinte(255, 241, 218));
        if (pastille(dl, s, {x + 180 * s, 565 * s, 150 * s, 50 * s}, "Fran\xC3\xA7" "ais", c.langue == 1)) c.langue = 1;
        if (pastille(dl, s, {x + 345 * s, 565 * s, 135 * s, 50 * s}, "English", c.langue == 2)) c.langue = 2;
        if (pastille(dl, s, {x, 660 * s, 480 * s, 54 * s}, tr("\xE2\x80\xB9  Retour", "\xE2\x80\xB9  Back"), false)) reglages = false;
    }
    static constexpr int NB_FONDS = 4;  // accueil, histoire, versus, tournoi

    gui::NkGuiFont titre, texte;
    bool fondPret[NB_FONDS]{};
    float32 opacite[NB_FONDS] = {1.0f, 0.0f, 0.0f, 0.0f};
    float32 temps = 0.0f, dt = 0.016f, fondu = 0.0f;
    float32 ouvert = 0.0f;      // sous-menu Jouer, 0 a 1
    float32 panneau = 0.0f;     // reglages, 0 a 1
    float32 surbrillanceY = -1.0f;
    float32 sx = 0.0f, sy = 0.0f;
    bool clic = false, jouerOuvert = false, reglages = false, confirmer = false;
    int etape = 0;

    static constexpr int NB_ETAPES = 6;
    bool charge() const { return etape >= NB_ETAPES && temps > 1.5f; }

    // Une ressource par image, pour que la barre avance pendant le chargement.
    template <class App> void chargerEtape(App &app, float32 s) {
        if (etape < NB_FONDS) {
            const char *noms[NB_FONDS] = {"home", "story", "versus", "tournament"};
            char chemin[96];
            nkentseu::NkSPrintf(chemin, "ressources/images/%s.jpeg", noms[etape]);
            nkentseu::NkImage image;
            fondPret[etape] = image.Load(chemin, 4) &&
                app.TeleverserImage(0x44414D00u + static_cast<unsigned>(etape), image.Pixels(), image.Width(), image.Height());
        } else if (etape == NB_FONDS) {
            const float32 k = s * app.EchelleRendu();
            titre.texId = 0x44414D10u;
            texte.texId = 0x44414D11u;
            if (titre.LoadFromFile("ressources/polices/LilitaOne.ttf", 92.0f * k)) app.ConvertirEtTeleverserPolice(titre);
            if (texte.LoadFromFile("ressources/polices/Fredoka.ttf", 26.0f * k)) app.ConvertirEtTeleverserPolice(texte);
        }
        ++etape;
    }

    void ecrire(gui::NkGuiDrawList &dl, gui::NkGuiFont &f, float32 x, float32 y, const char *t, const gui::NkColor &c) {
        if (f.Valid()) nkentseu::renderer::NkTexte(dl, &f, x, y, t, c);
    }

    void dessinerFond(gui::NkGuiDrawList &dl, float32 w, float32 h) {
        dl.AddRectFilled(gui::NkRect{0, 0, w, h}, teinte(18, 14, 20));
        // Les images (16:9) couvrent la fenetre, calees a droite.
        const float32 e = fmaxf(w / 1344.0f, h / 756.0f);
        const gui::NkRect r{w - 1344.0f * e, (h - 756.0f * e) * 0.5f, 1344.0f * e, 756.0f * e};
        for (int i = 0; i < NB_FONDS; ++i) {
            if (fondPret[i] && opacite[i] > 0.01f)
                dl.AddImage(0x44414D00u + static_cast<unsigned>(i), r, {0, 0}, {1, 1}, teinte(255, 255, 255, opacite[i]));
        }
    }

    void dessinerTitre(gui::NkGuiDrawList &dl, float32 s) {
        const char *lignes[2] = {"CROSSROAD", "CHECKERS"};
        for (int i = 0; i < 2; ++i) {
            const float32 x = 72 * s, y = (90 + 82 * i) * s, b = 6 * s;
            for (int a = 0; a < 12; ++a)  // contour prune
                ecrire(dl, titre, x + b * cosf(a * 0.5236f), y + b * sinf(a * 0.5236f) + 2 * s, lignes[i], teinte(90, 27, 74));
            ecrire(dl, titre, x, y, lignes[i], teinte(255, 241, 218));
            ecrire(dl, titre, x, y, "C", teinte(255, 154, 74));
        }
    }

    // Trois pions qui sautent l'un apres l'autre, puis la barre.
    void dessinerChargement(gui::NkGuiDrawList &dl, float32 s) {
        for (int i = 0; i < 3; ++i) {
            const float32 saut = fmaxf(0.0f, sinf(temps * 5.0f - i * 0.9f));
            const float32 x = (100 + 56 * i) * s, y = (590 - 30 * saut) * s;
            const float32 ecrase = saut < 0.05f ? 1.12f : 1.0f;
            dl.AddEllipseFilled({x, 612 * s}, 17 * s, 4 * s, teinte(0, 0, 0, 0.5f));
            dl.AddEllipseFilled({x, y + 7 * s}, 21 * ecrase * s, 13 / ecrase * s, i == 1 ? teinte(191, 169, 140) : teinte(180, 83, 31));
            dl.AddEllipseFilled({x, y}, 21 * ecrase * s, 13 / ecrase * s, i == 1 ? teinte(255, 241, 218) : teinte(245, 133, 63));
        }
        const float32 part = fminf(static_cast<float32>(etape) / NB_ETAPES, temps / 1.5f);
        dl.AddRectFilled(gui::NkRect{72 * s, 630 * s, 520 * s, 28 * s}, teinte(42, 31, 38), 14 * s);
        dl.AddRectFilled(gui::NkRect{76 * s, 634 * s, 512 * part * s, 20 * s}, teinte(245, 133, 63), 10 * s);
        ecrire(dl, texte, 72 * s, 676 * s, tr("Chargement\xE2\x80\xA6", "Loading\xE2\x80\xA6"), teinte(255, 241, 218));
    }

    // Un bouton : renvoie vrai au clic. La surbrillance orange suit la souris.
    bool bouton(gui::NkGuiDrawList &dl, float32 s, float32 y, float32 retrait, const char *nom,
                float32 alpha, bool &survole) {
        const gui::NkRect r{(72 + retrait) * s, y * s, (414 - retrait) * s, 54 * s};
        survole = alpha > 0.5f && sx >= r.x && sx <= r.x + r.w && sy >= r.y && sy <= r.y + r.h;
        dl.AddRectFilled(r, teinte(107, 74, 86, alpha), 27 * s);
        dl.AddRectFilled(gui::NkRect{r.x + 3 * s, r.y + 3 * s, r.w - 6 * s, r.h - 6 * s}, teinte(34, 26, 33, alpha), 24 * s);
        if (survole) {
            surbrillanceY = surbrillanceY < 0 ? y : glisser(surbrillanceY, y, dt, 22.0f);
            dl.AddRectFilled(gui::NkRect{r.x, surbrillanceY * s, r.w, r.h}, teinte(245, 133, 63, alpha), 27 * s);
        }
        ecrire(dl, texte, r.x + 28 * s, r.y + 12 * s, nom, teinte(255, 248, 236, alpha));
        return survole && clic;
    }

    Action dessiner(gui::NkGuiDrawList &dl, float32 w, float32 h, bool peutReprendre, Choix &choix) {
        anglais = choix.langue == 2;
        const float32 s = fminf(w / 1440.0f, h / 900.0f);
        dessinerFond(dl, w, h);
        dessinerTitre(dl, s);
        if (!charge()) {
            dessinerChargement(dl, s);
            clic = false;
            return Action::Aucune;
        }
        Action action = Action::Aucune;
        int voulu = 0;
        bool survol = false;
        ouvert = glisser(ouvert, jouerOuvert ? 1.0f : 0.0f, dt, 12.0f);
        panneau = glisser(panneau, reglages ? 1.0f : 0.0f, dt, 10.0f);
        float32 y = 320;
        if (bouton(dl, s, y, 0, tr("Jouer", "Play"), 1.0f, survol)) jouerOuvert = !jouerOuvert;
        y += 66;
        if (ouvert > 0.02f) {
            bouton(dl, s, y, 30, tr("Histoire  (bient\xC3\xB4t)", "Story  (soon)"), ouvert, survol);
            if (survol) voulu = 1;
            if (bouton(dl, s, y + 62 * ouvert, 30, tr("Versus : sur ce PC", "Versus: this PC"), ouvert, survol)) action = Action::NouvellePartie;
            if (survol) voulu = 2;
            bouton(dl, s, y + 124 * ouvert, 30, tr("Tournoi  (bient\xC3\xB4t)", "Tournament  (soon)"), ouvert, survol);
            if (survol) voulu = 3;
            y += 190 * ouvert;
        }
        if (peutReprendre) {
            if (bouton(dl, s, y, 0, tr("Reprendre", "Resume"), 1.0f, survol)) action = Action::Reprendre;
            y += 66;
        }
        if (bouton(dl, s, y, 0, tr("R\xC3\xA9glages", "Settings"), 1.0f, survol)) reglages = !reglages;
        y += 66;
        if (bouton(dl, s, y, 0, confirmer ? tr("Confirmer : quitter", "Confirm: quit") : tr("Quitter", "Quit"), 1.0f, survol)) {
            if (confirmer) action = Action::Quitter;
            confirmer = true;
        } else if (clic) {
            confirmer = false;
        }
        for (int i = 0; i < NB_FONDS; ++i) opacite[i] = glisser(opacite[i], i == voulu ? 1.0f : 0.0f, dt, 8.0f);
        dessinerReglages(dl, w, s, choix);
        clic = false;
        // Fondu d'entree apres le chargement.
        fondu = glisser(fondu, 1.0f, dt, 6.0f);
        if (fondu < 0.99f) dl.AddRectFilled(gui::NkRect{0, 0, w, h}, teinte(18, 14, 20, 1.0f - fondu));
        return action;
    }
};

} // namespace dames::menu
