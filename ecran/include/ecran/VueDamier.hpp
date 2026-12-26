#pragma once

#include "NKGui/Core/NkGuiDrawList.h"
#include "ecran/ThemeDamier.hpp"
#include "regles/Partie.hpp"

// Tout est dans l'en-tete : ainsi la bibliotheque ecran se construit sans le kit, et seul le
// programme qui affiche le damier (il a deja le kit) compile ce dessin.
namespace dames::ecran {

// Ou se trouvent les cases a l'ecran, en pixels.
struct GeometrieDamier {
    nkentseu::nkgui::NkRect cases{0.f, 0.f, 0.f, 0.f};  // le carre des 100 cases, sans le cadre
    float taille = 0.f;                                 // le cote d'une case
};

// zone : le carre donne par la mise en page. Le cadre prend 4 % de chaque cote.
inline GeometrieDamier calculerGeometrie(const nkentseu::nkgui::NkRect& zone) {
    GeometrieDamier g;
    // Des nombres entiers de pixels : toutes les cases ont exactement la meme taille.
    g.taille = static_cast<float>(static_cast<int>(zone.w * 0.92f / 10.f));
    const float cote = 10.f * g.taille;
    g.cases = {static_cast<float>(static_cast<int>(zone.x + (zone.w - cote) * 0.5f)),
               static_cast<float>(static_cast<int>(zone.y + (zone.h - cote) * 0.5f)), cote, cote};
    return g;
}

// Le rectangle d'une case. La ligne 0 est en haut (les noirs), la colonne 0 a gauche.
inline nkentseu::nkgui::NkRect rectCase(const GeometrieDamier& g, int ligne, int colonne) {
    return {g.cases.x + static_cast<float>(colonne) * g.taille,
            g.cases.y + static_cast<float>(ligne) * g.taille, g.taille, g.taille};
}

inline void dessinerCases(nkentseu::nkgui::NkGuiDrawList& dl, const GeometrieDamier& g,
                          const ThemeDamier& theme) {
    // Un grand carre clair : il ne reste que les cases sombres a poser dessus.
    dl.AddRectFilled(g.cases, theme.caseClaire);

    // Une case est sombre quand (ligne + colonne) est impair.
    for (int ligne = 0; ligne < 10; ++ligne) {
        for (int colonne = 0; colonne < 10; ++colonne) {
            if ((ligne + colonne) % 2 != 0) {
                dl.AddRectFilled(rectCase(g, ligne, colonne), theme.caseSombre);
            }
        }
    }
}

// La couronne d'une dame, en or : cinq pointes a boule, et trois pierres sur le bandeau.
// centre : le milieu de la piece ; t : le cote de la case. Le contour fonce se dessine d'abord.
inline void dessinerCouronne(nkentseu::nkgui::NkGuiDrawList& dl, const nkentseu::nkgui::NkVec2& centre, float t) {
    using nkentseu::nkgui::NkColor;
    using nkentseu::nkgui::NkVec2;
    const NkColor dore{242, 190, 48, 255};
    const NkColor contour{92, 52, 10, 255};
    const NkColor rouge{196, 34, 48, 255};
    const NkColor bleu{36, 98, 190, 255};
    const auto point = [&](float x, float y) { return NkVec2{centre.x + x * t, centre.y + y * t}; };

    // De gauche a droite : un creux (indice pair), une pointe (indice impair), un creux...
    const NkVec2 bord[11] = {point(-0.19f, 0.12f),
                             point(-0.25f, -0.07f),  point(-0.165f, 0.02f),
                             point(-0.135f, -0.14f), point(-0.06f, 0.02f),
                             point(0.f, -0.17f),     point(0.06f, 0.02f),
                             point(0.135f, -0.14f),  point(0.165f, 0.02f),
                             point(0.25f, -0.07f),   point(0.19f, 0.12f)};
    dl.AddPolylineLisse(bord, 11, contour, 0.05f * t, true);
    for (int i = 1; i < 11; i += 2) dl.AddCircleFilled(bord[i], 0.052f * t, contour);
    dl.AddRectFilled({centre.x - 0.225f * t, centre.y + 0.095f * t, 0.45f * t, 0.115f * t}, contour, 0.03f * t);

    const NkVec2 corps[4] = {bord[0], bord[2], bord[8], bord[10]};
    dl.AddConvexPolyFilled(corps, 4, dore);
    for (int i = 1; i < 11; i += 2) {
        dl.AddTriangleFilled(bord[i - 1], bord[i], bord[i + 1], dore);
        dl.AddCircleFilled(bord[i], 0.030f * t, dore);
    }
    dl.AddRectFilled({centre.x - 0.205f * t, centre.y + 0.115f * t, 0.41f * t, 0.075f * t}, dore, 0.02f * t);
    dl.AddCircleFilled(point(-0.12f, 0.152f), 0.024f * t, bleu);
    dl.AddCircleFilled(point(0.f, 0.152f), 0.024f * t, rouge);
    dl.AddCircleFilled(point(0.12f, 0.152f), 0.024f * t, bleu);
}

inline void dessinerPiece(nkentseu::nkgui::NkGuiDrawList& dl, const nkentseu::nkgui::NkRect& r,
                          const dames::regles::Piece& piece, const ThemeDamier& theme) {
    using nkentseu::nkgui::NkColor;
    using nkentseu::nkgui::NkVec2;
    const bool blanche = piece.couleur == dames::regles::Couleur::Blanc;
    const NkColor& fond = blanche ? theme.pieceBlanche : theme.pieceNoire;
    const NkColor& bord = blanche ? theme.bordBlanc : theme.bordNoir;

    const float t = r.w;
    const NkVec2 centre{r.x + t * 0.5f, r.y + t * 0.5f};
    dl.AddCircleFilled(NkVec2{centre.x, centre.y + 0.05f * t}, 0.40f * t, NkColor{0, 0, 0, 90});  // l'ombre
    dl.AddCircleFilled(centre, 0.40f * t, bord);
    dl.AddCircleFilled(centre, 0.36f * t, fond);
    if (piece.type == dames::regles::TypePiece::Dame) dessinerCouronne(dl, centre, t);
    else dl.AddCircle(centre, 0.24f * t, bord, 0.03f * t);
}

// Dessine le cadre, les cases et les pieces. Ne modifie jamais la partie.
inline void dessinerPlateau(nkentseu::nkgui::NkGuiDrawList& dl, const nkentseu::nkgui::NkRect& zone,
                            const dames::regles::SnapshotPartie& partie, const ThemeDamier& theme) {
    const GeometrieDamier g = calculerGeometrie(zone);
    dl.AddRectFilled(zone, theme.cadre, 0.015f * zone.w);
    const float trait = 0.004f * zone.w < 1.f ? 1.f : 0.004f * zone.w;
    dl.AddRectFilled({g.cases.x - trait, g.cases.y - trait, g.cases.w + 2.f * trait, g.cases.h + 2.f * trait},
                     theme.filet);
    dessinerCases(dl, g, theme);

    for (int ligne = 0; ligne < 10; ++ligne) {
        for (int colonne = 0; colonne < 10; ++colonne) {
            const dames::regles::Piece& piece = partie.plateau[ligne][colonne];
            if (piece.couleur == dames::regles::Couleur::Vide) continue;
            dessinerPiece(dl, rectCase(g, ligne, colonne), piece, theme);
        }
    }
}

} // namespace dames::ecran
