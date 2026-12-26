#pragma once

#include "NKGui/Core/NkGuiTypes.h"

namespace dames::ecran {

// Les couleurs d'un damier. Changer de theme ne change que l'apparence, jamais les regles.
struct ThemeDamier {
    const char* nom;
    nkentseu::nkgui::NkColor caseClaire;
    nkentseu::nkgui::NkColor caseSombre;
    nkentseu::nkgui::NkColor cadre;       // la bordure autour des cases
    nkentseu::nkgui::NkColor filet;       // le trait fin entre le cadre et les cases
    nkentseu::nkgui::NkColor pieceBlanche;
    nkentseu::nkgui::NkColor bordBlanc;   // l'anneau des pieces blanches
    nkentseu::nkgui::NkColor pieceNoire;
    nkentseu::nkgui::NkColor bordNoir;    // l'anneau des pieces noires
};

// Une couleur = {rouge, vert, bleu, opacite}, chaque nombre va de 0 a 255.
// L'ordre des couleurs est celui des champs de ThemeDamier.
inline constexpr ThemeDamier THEMES[] = {
    // Le damier en bois pose sur une table du carrefour.
    {"Bois",
     {227, 192, 142, 255}, {122, 74, 43, 255}, {74, 42, 24, 255}, {201, 154, 91, 255},
     {245, 233, 208, 255}, {176, 140, 92, 255}, {38, 24, 18, 255}, {190, 134, 84, 255}},
    // La route et le jaune des taxis.
    {"Goudron",
     {185, 183, 174, 255}, {75, 78, 82, 255}, {38, 40, 43, 255}, {242, 183, 5, 255},
     {244, 241, 230, 255}, {150, 147, 136, 255}, {23, 24, 26, 255}, {242, 183, 5, 255}},
    // Le carrefour la nuit, sous les lampes.
    {"Nuit",
     {72, 84, 134, 255}, {30, 36, 70, 255}, {13, 16, 36, 255}, {255, 158, 61, 255},
     {255, 227, 176, 255}, {226, 122, 30, 255}, {9, 11, 24, 255}, {53, 198, 217, 255}},
    // Un jardin, tout en verts.
    {"Jardin",
     {218, 240, 224, 255}, {6, 92, 29, 255}, {1, 26, 8, 255}, {160, 160, 160, 255},
     {240, 240, 240, 255}, {39, 79, 50, 255}, {30, 30, 30, 255}, {39, 79, 50, 255}},
};

inline constexpr int NB_THEMES = static_cast<int>(sizeof(THEMES) / sizeof(THEMES[0]));

} // namespace dames::ecran
