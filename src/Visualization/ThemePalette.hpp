#ifndef ARBORIS_THEME_PALETTE_HPP
#define ARBORIS_THEME_PALETTE_HPP

#include "imgui.h"

namespace arboris {

enum class ThemeKind {
    Dark,
    Light
};

struct ThemeColors {
    ImU32 windowBg = 0;
    ImU32 canvasBg = 0;
    ImU32 canvasGrid = 0;
    ImU32 textPrimary = 0;
    ImU32 textSecondary = 0;
    ImU32 nodeFill = 0;
    ImU32 nodeBorder = 0;
    ImU32 edgeNormal = 0;
    ImU32 accentPrimary = 0;

    // Estados semanticos accesibles (color + geometria)
    ImU32 stateComparing = 0;   // Ambar #F59E0B
    ImU32 stateFound = 0;       // Esmeralda #10B981
    ImU32 stateFrontier = 0;    // Cian #06B6D4
    ImU32 stateVisited = 0;     // Indigo #6366F1
    ImU32 stateImbalanced = 0;  // Rojo #EF4444
    ImU32 statePivot = 0;       // Violeta #A855F7
    ImU32 stateRemoval = 0;     // Carmesi #F43F5E
};

ThemeColors getThemeColors(ThemeKind theme) noexcept;
void applyImGuiTheme(ThemeKind theme);
void loadBestAvailableFont(float fontSize = 16.0f);

} // namespace arboris

#endif // ARBORIS_THEME_PALETTE_HPP
