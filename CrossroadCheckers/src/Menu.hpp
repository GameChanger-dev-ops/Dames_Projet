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
    bool pleinEcran;
};

struct Menu {
    bool appuye = false, anglais = false;
    // Une seule selection pour la souris et le clavier.
    int sel = 0, nb = 0, nbAvant = 1;
    bool valider = false, bouge = false;
    float32 mx = 0.0f, my = 0.0f;  // souris dans la fenetre ; sx, sy sont en unites de maquette
    int lateral = 0;  // fleches gauche (-1) et droite (+1)
    gui::NkRect halo{0, 0, 0, 0};

    void fleche(int pas) {
        sel = (sel + pas + nbAvant) % nbAvant;
    }
    bool viser(const gui::NkRect &r, bool clavier) {
        if (!clavier) return dans(r);
        const int i = nb++;
        if (bouge && dans(r)) sel = i;
        return sel == i;
    }
    bool active(const gui::NkRect &r, bool vise) const { return (clic && dans(r)) || (valider && vise); }

    // Halo qui glisse d'un bouton a l'autre, pulse, avec un pion pour curseur.
    void surligner(gui::NkGuiDrawList &dl, const gui::NkRect &r, float32 s, float32 alpha) {
        if (halo.w <= 0) halo = r;
        halo.x = glisser(halo.x, r.x, dt, 20.0f);
        halo.y = glisser(halo.y, r.y, dt, 20.0f);
        halo.w = glisser(halo.w, r.w, dt, 20.0f);
        halo.h = glisser(halo.h, r.h, dt, 20.0f);
        const float32 p = 0.5f + 0.5f * sinf(temps * 4.0f);
        for (int i = 3; i >= 1; --i) {
            const float32 m = (4 * i + 3 * p) * s;
            dl.AddRectFilled(gui::NkRect{halo.x - m, halo.y - m, halo.w + 2 * m, halo.h + 2 * m},
                             teinte(255, 154, 74, 0.10f * alpha), halo.h * 0.5f + m);
        }
        const float32 g = 3 * s;
        dl.AddRectFilled(gui::NkRect{halo.x - g, halo.y - g, halo.w + 2 * g, halo.h + 2 * g}, teinte(255, 241, 218, alpha), halo.h * 0.5f + g);
        dl.AddRectFilled(halo, teinte(245, 133, 63, alpha), halo.h * 0.5f);
        const float32 px = halo.x - (26 - 4 * p) * s, py = halo.y + halo.h * 0.5f;
        dl.AddEllipseFilled({px, py + 4 * s}, 13 * s, 9 * s, teinte(180, 83, 31, alpha));
        dl.AddEllipseFilled({px, py}, 13 * s, 9 * s, teinte(255, 154, 74, alpha));
    }
    int curseur = 0;  // curseur en cours de glisser : 1 musique, 2 effets
    const char *tr(const char *fr, const char *en) const { return anglais ? en : fr; }

    bool dans(const gui::NkRect &r) const { return sx >= r.x && sx <= r.x + r.w && sy >= r.y && sy <= r.y + r.h; }

    void reglette(gui::NkGuiDrawList &dl, float32 s, float32 x, float32 y, const char *nom, float32 &v, int id) {
        const float32 px = x + 180 * s, l = 280 * s;
        if (clic && dans(gui::NkRect{px - 14 * s, y * s, l + 28 * s, 36 * s})) curseur = id;
        if (curseur == id) v = fminf(1.0f, fmaxf(0.0f, (sx - px) / l));
        const bool vise = viser(gui::NkRect{x, y * s, 480 * s, 36 * s}, true);
        if (vise) {
            v = fminf(1.0f, fmaxf(0.0f, v + 0.05f * lateral));
            dl.AddRectFilled(gui::NkRect{x - 12 * s, (y - 8) * s, 500 * s, 52 * s}, teinte(245, 133, 63, 0.22f), 26 * s);
        }
        ecrire(dl, textes[jeu], x, y * s, nom, teinte(255, 241, 218));
        dl.AddRectFilled(gui::NkRect{px, (y + 11) * s, l, 14 * s}, teinte(58, 44, 54), 7 * s);
        dl.AddRectFilled(gui::NkRect{px, (y + 11) * s, l * v, 14 * s}, teinte(245, 133, 63), 7 * s);
        dl.AddCircleFilled({px + l * v, (y + 18) * s}, 15 * s, teinte(255, 241, 218));
    }

    bool pastille(gui::NkGuiDrawList &dl, float32 s, const gui::NkRect &r, const char *nom, bool choisie) {
        const bool vise = viser(r, true);
        if (vise) dl.AddRectFilled(gui::NkRect{r.x - 5 * s, r.y - 5 * s, r.w + 10 * s, r.h + 10 * s}, teinte(255, 241, 218), r.h * 0.5f + 5 * s);
        dl.AddRectFilled(r, choisie || vise ? teinte(245, 133, 63) : teinte(107, 74, 86), r.h * 0.5f);
        if (!choisie)
            dl.AddRectFilled(gui::NkRect{r.x + 3 * s, r.y + 3 * s, r.w - 6 * s, r.h - 6 * s}, teinte(34, 26, 33), r.h * 0.5f - 3 * s);
        ecrire(dl, textes[jeu], r.x + 24 * s, r.y + (r.h - 32 * s) * 0.5f, nom, teinte(255, 248, 236));
        return active(r, vise);
    }

    void dessinerReglages(gui::NkGuiDrawList &dl, float32 w, float32 s, Choix &c) {
        if (!appuye) curseur = 0;
        if (panneau < 0.02f) return;
        const float32 gauche = w - 560 * s * panneau, x = gauche + 40 * s;
        dl.AddRectFilled(gui::NkRect{gauche, 250 * s, 600 * s, 500 * s}, teinte(24, 17, 25, 0.94f), 36 * s);
        if (pastille(dl, s, {x, 275 * s, 230 * s, 52 * s}, tr("Son", "Sound"), onglet == 0)) onglet = 0;
        if (pastille(dl, s, {x + 250 * s, 275 * s, 230 * s, 52 * s}, tr("Affichage", "Display"), onglet == 1)) onglet = 1;
        if (onglet == 0) {
            reglette(dl, s, x, 370, tr("Musique", "Music"), c.musique, 1);
            reglette(dl, s, x, 440, tr("Effets", "Effects"), c.effets, 2);
            if (pastille(dl, s, {x, 520 * s, 300 * s, 50 * s}, c.coupe ? tr("Son coup\xC3\xA9", "Sound off") : tr("Son activ\xC3\xA9", "Sound on"), c.coupe))
                c.coupe = !c.coupe;
        } else {
            if (pastille(dl, s, {x, 370 * s, 340 * s, 50 * s}, tr("Plein \xC3\xA9" "cran (F11)", "Fullscreen (F11)"), c.pleinEcran))
                c.pleinEcran = !c.pleinEcran;
            ecrire(dl, textes[jeu], x, 465 * s, tr("Langue", "Language"), teinte(255, 241, 218));
            if (pastille(dl, s, {x + 180 * s, 455 * s, 150 * s, 50 * s}, "Fran\xC3\xA7" "ais", c.langue == 1)) c.langue = 1;
            if (pastille(dl, s, {x + 345 * s, 455 * s, 135 * s, 50 * s}, "English", c.langue == 2)) c.langue = 2;
        }
        if (pastille(dl, s, {x, 660 * s, 480 * s, 54 * s}, tr("\xE2\x80\xB9  Retour", "\xE2\x80\xB9  Back"), false)) reglages = false;
    }
    static constexpr int NB_FONDS = 4;  // accueil, histoire, versus, tournoi

    gui::NkGuiFont titres[2], textes[2], lettres[2];  // fenetre, plein ecran
    float32 echelles[2] = {1.0f, 1.2f};
    int jeu = 0, onglet = 0;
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
            // Un seul jeu de polices, a la taille de la maquette agrandie au besoin en plein ecran.
            (void)s;
            for (int j = 0; j < 1; ++j) {
                const float32 k = echelles[j] * app.EchelleRendu();
                gui::NkGuiFont *polices[3] = {&titres[j], &textes[j], &lettres[j]};
                const float32 tailles[3] = {92.0f, 26.0f, 205.0f};
                for (int i = 0; i < 3; ++i) {
                    polices[i]->texId = 0x44414D10u + static_cast<unsigned>(j * 3 + i);
                    if (polices[i]->LoadFromFile(i == 1 ? "ressources/polices/Fredoka.ttf" : "ressources/polices/LilitaOne.ttf", tailles[i] * k))
                        app.ConvertirEtTeleverserPolice(*polices[i]);
                }
            }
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

    // Un seul grand C pour les deux mots.
    void dessinerTitre(gui::NkGuiDrawList &dl, float32 s) {
        const auto contour = [&](gui::NkGuiFont &f, float32 x, float32 y, const char *t, const gui::NkColor &c) {
            for (int a = 0; a < 12; ++a)
                ecrire(dl, f, x + 6 * s * cosf(a * 0.5236f), y + 6 * s * sinf(a * 0.5236f) + 2 * s, t, teinte(90, 27, 74));
            ecrire(dl, f, x, y, t, c);
        };
        const float32 x = 66 * s + (lettres[jeu].Valid() ? nkentseu::renderer::NkTexteLargeur(&lettres[jeu], "C") : 100 * s);
        contour(titres[jeu], x, 90 * s, "ROSSROAD", teinte(255, 241, 218));
        contour(titres[jeu], x, 172 * s, "HECKERS", teinte(255, 241, 218));
        contour(lettres[jeu], 62 * s, 68 * s, "C", teinte(255, 154, 74));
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
        ecrire(dl, textes[jeu], 72 * s, 676 * s, tr("Chargement\xE2\x80\xA6", "Loading\xE2\x80\xA6"), teinte(255, 241, 218));
    }

    // Un bouton : renvoie vrai au clic. La surbrillance orange suit la souris.
    bool bouton(gui::NkGuiDrawList &dl, float32 s, float32 y, float32 retrait, const char *nom,
                float32 alpha, bool &survole) {
        const gui::NkRect r{(72 + retrait) * s, y * s, (414 - retrait) * s, 54 * s};
        const bool clavier = alpha > 0.5f && !reglages;
        survole = alpha > 0.5f && viser(r, clavier);
        dl.AddRectFilled(r, teinte(107, 74, 86, alpha), 27 * s);
        dl.AddRectFilled(gui::NkRect{r.x + 3 * s, r.y + 3 * s, r.w - 6 * s, r.h - 6 * s}, teinte(34, 26, 33, alpha), 24 * s);
        if (survole) surligner(dl, r, s, alpha);
        ecrire(dl, textes[jeu], r.x + 28 * s, r.y + 12 * s, nom, teinte(255, 248, 236, alpha));
        return alpha > 0.5f && active(r, survole && clavier);
    }

    // Tout se dessine a la taille de la maquette (hauteur 900), puis les sommets sont
    // mis a l'echelle : textes et formes retrecissent ensemble, quelle que soit la fenetre.
    Action dessiner(gui::NkGuiDrawList &dl, float32 w, float32 h, bool peutReprendre, Choix &choix) {
        const float32 k = fminf(w / 1440.0f, h / 900.0f);
        const float32 oy = (h - 900.0f * k) * 0.5f;
        sx = mx / k;
        sy = (my - oy) / k;
        dessinerFond(dl, w, h);
        const auto debut = dl.vtx.Size();
        dl.PushClipRect(gui::NkRect{-20000.0f, -20000.0f, 40000.0f, 40000.0f}, false);
        const Action action = dessinerContenu(dl, w / k, peutReprendre, choix);
        dl.PopClipRect();
        for (auto i = debut; i < dl.vtx.Size(); ++i) {
            dl.vtx[i].pos.x *= k;
            dl.vtx[i].pos.y = oy + dl.vtx[i].pos.y * k;
        }
        if (charge() && fondu < 0.99f) dl.AddRectFilled(gui::NkRect{0, 0, w, h}, teinte(18, 14, 20, 1.0f - fondu));
        return action;
    }

    Action dessinerContenu(gui::NkGuiDrawList &dl, float32 w, bool peutReprendre, Choix &choix) {
        anglais = choix.langue == 2;
        const float32 s = 1.0f;
        nb = 0;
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
            // Lignes d'arborescence : un tronc sous Jouer, une branche par choix.
            const gui::NkColor trait = teinte(245, 133, 63, 0.8f * ouvert);
            dl.AddRectFilled(gui::NkRect{84 * s, (y - 12) * s, 3 * s, (27 + 12 + 124 * ouvert) * s}, trait);
            for (int i = 0; i < 3; ++i)
                dl.AddRectFilled(gui::NkRect{84 * s, (y + 27 + 62 * ouvert * i) * s, 18 * s, 3 * s}, trait);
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
        nbAvant = nb > 0 ? nb : 1;
        if (sel >= nbAvant) sel = 0;
        clic = valider = bouge = false;
        lateral = 0;
        // Fondu d'entree apres le chargement.
        fondu = glisser(fondu, 1.0f, dt, 6.0f);
        return action;
    }
};

} // namespace dames::menu
