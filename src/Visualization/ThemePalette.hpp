#ifndef ARBORIS_THEME_PALETTE_HPP
#define ARBORIS_THEME_PALETTE_HPP

#include "imgui.h"

namespace arboris {

enum class ThemeKind {
    Dark,
    Light
};

/// Conjunto de fuentes cargadas para establecer jerarquia tipografica en la interfaz.
struct FontSet {
    ImFont* regular = nullptr;
    ImFont* bold = nullptr;
    ImFont* small = nullptr;
};

/// Tokens semanticos de color para mantener contraste WCAG AA en tema Oscuro y Claro.
struct ThemeColors {
    ImU32 windowBg = 0;
    ImU32 surfaceCard = 0;
    ImU32 surfaceElevated = 0;
    ImU32 borderSubtle = 0;
    ImU32 canvasBg = 0;
    ImU32 canvasGrid = 0;
    ImU32 dotGridColor = 0;
    ImU32 hudBg = 0;
    ImU32 shadowColor = 0;

    ImU32 textPrimary = 0;
    ImU32 textSecondary = 0;

    ImU32 nodeFill = 0;
    ImU32 nodeBorder = 0;
    ImU32 edgeNormal = 0;
    ImU32 accentPrimary = 0;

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
FontSet loadBestAvailableFont(float baseSize = 16.0f);

} // namespace arboris

#endif // ARBORIS_THEME_PALETTE_HPP
