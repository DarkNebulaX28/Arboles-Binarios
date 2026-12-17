#ifndef ARBORIS_THEME_PALETTE_HPP
#define ARBORIS_THEME_PALETTE_HPP

#include "imgui.h"

namespace arboris {

enum class ThemeKind {
    Dark,
    Light
};

/// Conjunto de fuentes Sans + Mono para jerarquia tipografica y alineacion tabular.
struct FontSet {
    ImFont* regular = nullptr;
    ImFont* bold = nullptr;
    ImFont* monoBold = nullptr;
    ImFont* monoSmall = nullptr;
};

/// Tokens semanticos Obsidian Precision (Oscuro) y Warm Alabaster (Claro).
struct ThemeColors {
    ImU32 windowBg = 0;
    ImU32 surfaceCard = 0;
    ImU32 surfaceElevated = 0;
    ImU32 surfaceSunken = 0;
    ImU32 borderSubtle = 0;
    ImU32 canvasBg = 0;
    ImU32 dotGridColor = 0;
    ImU32 hudBg = 0;
    ImU32 shadowColor = 0;

    ImU32 textPrimary = 0;
    ImU32 textSecondary = 0;

    ImU32 nodeFill = 0;
    ImU32 nodeBorder = 0;
    ImU32 edgeNormal = 0;
    ImU32 accentPrimary = 0;
    ImU32 accentBright = 0;

    ImVec4 buttonPrimary{};
    ImVec4 buttonPrimaryHover{};
    ImVec4 buttonPrimaryActive{};
    ImVec4 buttonPrimaryText{};

    ImVec4 buttonSecondary{};
    ImVec4 buttonSecondaryHover{};
    ImVec4 buttonSecondaryActive{};
    ImVec4 buttonSecondaryText{};

    ImVec4 buttonDanger{};
    ImVec4 buttonDangerHover{};
    ImVec4 buttonDangerActive{};
    ImVec4 buttonDangerText{};

    ImVec4 bannerSuccessBg{};
    ImVec4 bannerErrorBg{};

    // Estados semanticos accesibles (color + geometria)
    ImU32 stateComparing = 0;   // Warm Amber #FFB95F
    ImU32 stateFound = 0;       // Botanical Emerald #10B981
    ImU32 stateFrontier = 0;    // Ice Cyan #2FD9F4
    ImU32 stateVisited = 0;     // Indigo #818CF8
    ImU32 stateImbalanced = 0;  // Coral #FB7185
    ImU32 statePivot = 0;       // Violet #C084FC
    ImU32 stateRemoval = 0;     // Crimson #F43F5E
};

ThemeColors getThemeColors(ThemeKind theme) noexcept;
void applyImGuiTheme(ThemeKind theme);
FontSet loadBestAvailableFont(float baseSize = 15.5f);

} // namespace arboris

#endif // ARBORIS_THEME_PALETTE_HPP
