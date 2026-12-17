#include "Visualization/ThemePalette.hpp"

#include <cstdlib>
#include <fstream>
#include <string>

namespace arboris {

namespace {

ImVec4 hexToVec4(unsigned int hex, float alpha = 1.0f) noexcept {
    const float r = static_cast<float>((hex >> 16) & 0xFFU) / 255.0f;
    const float g = static_cast<float>((hex >> 8) & 0xFFU) / 255.0f;
    const float b = static_cast<float>(hex & 0xFFU) / 255.0f;
    return ImVec4(r, g, b, alpha);
}

ImU32 hexToU32(unsigned int hex, unsigned int alpha = 255U) noexcept {
    const unsigned int r = (hex >> 16) & 0xFFU;
    const unsigned int g = (hex >> 8) & 0xFFU;
    const unsigned int b = hex & 0xFFU;
    return IM_COL32(r, g, b, alpha);
}

bool fileExists(const std::string& path) {
    std::ifstream in(path);
    return in.good();
}

ImFont* tryLoadFontChain(ImGuiIO& io,
                         const char* const* paths,
                         std::size_t count,
                         float size,
                         const ImWchar* ranges) {
    for (std::size_t i = 0; i < count; ++i) {
        if (paths[i] != nullptr && fileExists(paths[i])) {
            return io.Fonts->AddFontFromFileTTF(paths[i], size, nullptr, ranges);
        }
    }
    return nullptr;
}

} // namespace

ThemeColors getThemeColors(ThemeKind theme) noexcept {
    ThemeColors colors;
    colors.stateComparing = hexToU32(0xFFB95F);
    colors.stateFound = hexToU32(0x10B981);
    colors.stateFrontier = hexToU32(0x2FD9F4);
    colors.stateVisited = hexToU32(0x818CF8);
    colors.stateImbalanced = hexToU32(0xFB7185);
    colors.statePivot = hexToU32(0xC084FC);
    colors.stateRemoval = hexToU32(0xF43F5E);

    if (theme == ThemeKind::Light) {
        colors.windowBg = hexToU32(0xF2F0EB);
        colors.surfaceCard = hexToU32(0xFFFFFF);
        colors.surfaceElevated = hexToU32(0xE9E6DF);
        colors.surfaceSunken = hexToU32(0xE5E1D8);
        colors.borderSubtle = hexToU32(0xDAD6CC);
        colors.canvasBg = hexToU32(0xFAF9F6);
        colors.dotGridColor = hexToU32(0xD8D3C7);
        colors.hudBg = hexToU32(0xFFFFFF, 244U);
        colors.shadowColor = hexToU32(0x14161A, 26U);

        colors.textPrimary = hexToU32(0x14161A);
        colors.textSecondary = hexToU32(0x5B616E);

        colors.nodeFill = hexToU32(0xFFFFFF);
        colors.nodeBorder = hexToU32(0x94A3B8);
        colors.edgeNormal = hexToU32(0xC8C4BA);
        colors.accentPrimary = hexToU32(0x059669);
        colors.accentBright = hexToU32(0x047857);

        colors.buttonPrimary = hexToVec4(0x059669);
        colors.buttonPrimaryHover = hexToVec4(0x047857);
        colors.buttonPrimaryActive = hexToVec4(0x065F46);
        colors.buttonPrimaryText = hexToVec4(0xFFFFFF);

        colors.buttonSecondary = hexToVec4(0xECE9E1);
        colors.buttonSecondaryHover = hexToVec4(0xE2DED4);
        colors.buttonSecondaryActive = hexToVec4(0xD5D0C4);
        colors.buttonSecondaryText = hexToVec4(0x14161A);

        colors.buttonDanger = hexToVec4(0xFEE2E2);
        colors.buttonDangerHover = hexToVec4(0xFECACA);
        colors.buttonDangerActive = hexToVec4(0xFCA5A5);
        colors.buttonDangerText = hexToVec4(0xB91C1C);

        colors.bannerSuccessBg = hexToVec4(0xDCFCE7);
        colors.bannerErrorBg = hexToVec4(0xFEE2E2);
        return colors;
    }

    // Obsidian Precision (Dark)
    colors.windowBg = hexToU32(0x141519);
    colors.surfaceCard = hexToU32(0x1B1D23);
    colors.surfaceElevated = hexToU32(0x23262E);
    colors.surfaceSunken = hexToU32(0x0D0E11);
    colors.borderSubtle = hexToU32(0x2B3135);
    colors.canvasBg = hexToU32(0x0C0D10);
    colors.dotGridColor = hexToU32(0x22252C);
    colors.hudBg = hexToU32(0x16181E, 238U);
    colors.shadowColor = hexToU32(0x000000, 105U);

    colors.textPrimary = hexToU32(0xE8EAEF);
    colors.textSecondary = hexToU32(0x8F98A3);

    colors.nodeFill = hexToU32(0x1B1D23);
    colors.nodeBorder = hexToU32(0x3C4A42);
    colors.edgeNormal = hexToU32(0x353E3B);
    colors.accentPrimary = hexToU32(0x10B981);
    colors.accentBright = hexToU32(0x4EDEA3);

    colors.buttonPrimary = hexToVec4(0x10B981);
    colors.buttonPrimaryHover = hexToVec4(0x22C992);
    colors.buttonPrimaryActive = hexToVec4(0x059669);
    colors.buttonPrimaryText = hexToVec4(0x002113);

    colors.buttonSecondary = hexToVec4(0x1D1F25);
    colors.buttonSecondaryHover = hexToVec4(0x262A32);
    colors.buttonSecondaryActive = hexToVec4(0x2E333D);
    colors.buttonSecondaryText = hexToVec4(0xE3E5EA);

    colors.buttonDanger = hexToVec4(0x291619);
    colors.buttonDangerHover = hexToVec4(0x3E1D22);
    colors.buttonDangerActive = hexToVec4(0x54232A);
    colors.buttonDangerText = hexToVec4(0xFDA4AF);

    colors.bannerSuccessBg = hexToVec4(0x064E3B, 0.55f);
    colors.bannerErrorBg = hexToVec4(0x7F1D1D, 0.55f);
    return colors;
}

void applyImGuiTheme(ThemeKind theme) {
    ImGuiStyle& style = ImGui::GetStyle();
    const ThemeColors tokens = getThemeColors(theme);

    style.WindowRounding = 0.0f;
    style.ChildRounding = 8.0f;
    style.FrameRounding = 6.0f;
    style.PopupRounding = 10.0f;
    style.ScrollbarRounding = 8.0f;
    style.GrabRounding = 6.0f;
    style.WindowPadding = ImVec2(14.0f, 12.0f);
    style.FramePadding = ImVec2(10.0f, 7.0f);
    style.ItemSpacing = ImVec2(8.0f, 8.0f);
    style.WindowBorderSize = 1.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;
    style.ScrollbarSize = 9.0f;

    if (theme == ThemeKind::Light) {
        ImGui::StyleColorsLight(&style);
        style.Colors[ImGuiCol_WindowBg] = hexToVec4(0xF2F0EB);
        style.Colors[ImGuiCol_ChildBg] = hexToVec4(0xFFFFFF);
        style.Colors[ImGuiCol_PopupBg] = hexToVec4(0xFFFFFF);
        style.Colors[ImGuiCol_Border] = hexToVec4(0xDAD6CC);
        style.Colors[ImGuiCol_Text] = hexToVec4(0x14161A);
        style.Colors[ImGuiCol_TextDisabled] = hexToVec4(0x5B616E);
        style.Colors[ImGuiCol_FrameBg] = hexToVec4(0xFFFFFF);
        style.Colors[ImGuiCol_FrameBgHovered] = hexToVec4(0xECE9E1);
        style.Colors[ImGuiCol_FrameBgActive] = hexToVec4(0xD1FAE5);
        style.Colors[ImGuiCol_Button] = tokens.buttonSecondary;
        style.Colors[ImGuiCol_ButtonHovered] = tokens.buttonSecondaryHover;
        style.Colors[ImGuiCol_ButtonActive] = tokens.buttonSecondaryActive;
        style.Colors[ImGuiCol_Header] = hexToVec4(0xD1FAE5);
        style.Colors[ImGuiCol_HeaderHovered] = hexToVec4(0xA7F3D0);
        style.Colors[ImGuiCol_HeaderActive] = hexToVec4(0x6EE7B7);
        style.Colors[ImGuiCol_CheckMark] = hexToVec4(0x059669);
        style.Colors[ImGuiCol_SliderGrab] = hexToVec4(0x059669);
        style.Colors[ImGuiCol_SliderGrabActive] = hexToVec4(0x047857);
        style.Colors[ImGuiCol_PlotHistogram] = hexToVec4(0x059669);
        return;
    }

    ImGui::StyleColorsDark(&style);
    style.Colors[ImGuiCol_WindowBg] = hexToVec4(0x141519);
    style.Colors[ImGuiCol_ChildBg] = hexToVec4(0x1B1D23);
    style.Colors[ImGuiCol_PopupBg] = hexToVec4(0x1B1D23);
    style.Colors[ImGuiCol_Border] = hexToVec4(0x2B3135);
    style.Colors[ImGuiCol_Text] = hexToVec4(0xE8EAEF);
    style.Colors[ImGuiCol_TextDisabled] = hexToVec4(0x8F98A3);
    style.Colors[ImGuiCol_FrameBg] = hexToVec4(0x0D0E11);
    style.Colors[ImGuiCol_FrameBgHovered] = hexToVec4(0x1B1D23);
    style.Colors[ImGuiCol_FrameBgActive] = hexToVec4(0x064E3B, 0.55f);
    style.Colors[ImGuiCol_Button] = tokens.buttonSecondary;
    style.Colors[ImGuiCol_ButtonHovered] = tokens.buttonSecondaryHover;
    style.Colors[ImGuiCol_ButtonActive] = tokens.buttonSecondaryActive;
    style.Colors[ImGuiCol_Header] = hexToVec4(0x064E3B, 0.65f);
    style.Colors[ImGuiCol_HeaderHovered] = hexToVec4(0x10B981, 0.35f);
    style.Colors[ImGuiCol_HeaderActive] = hexToVec4(0x10B981, 0.55f);
    style.Colors[ImGuiCol_CheckMark] = hexToVec4(0x4EDEA3);
    style.Colors[ImGuiCol_SliderGrab] = hexToVec4(0x10B981);
    style.Colors[ImGuiCol_SliderGrabActive] = hexToVec4(0x4EDEA3);
    style.Colors[ImGuiCol_PlotHistogram] = hexToVec4(0x10B981);
}

FontSet loadBestAvailableFont(float baseSize) {
    ImGuiIO& io = ImGui::GetIO();
    static const ImWchar latinRanges[] = {
        0x0020,
        0x00FF,
        0,
    };

    FontSet fonts;

#ifdef _WIN32
    const char* winDir = std::getenv("WINDIR");
    if (winDir != nullptr) {
        const std::string segoe = std::string(winDir) + "\\Fonts\\segoeui.ttf";
        const std::string arial = std::string(winDir) + "\\Fonts\\arial.ttf";
        const std::string segoeBold = std::string(winDir) + "\\Fonts\\segoeuib.ttf";
        const std::string arialBold = std::string(winDir) + "\\Fonts\\arialbd.ttf";
        const std::string cascadia = std::string(winDir) + "\\Fonts\\CascadiaMono.ttf";
        const std::string consolas = std::string(winDir) + "\\Fonts\\consola.ttf";
        const std::string consolasBold = std::string(winDir) + "\\Fonts\\consolab.ttf";

        const char* regularPaths[] = {segoe.c_str(), arial.c_str()};
        const char* boldPaths[] = {segoeBold.c_str(), arialBold.c_str()};
        const char* monoBoldPaths[] = {consolasBold.c_str(), cascadia.c_str(), segoeBold.c_str()};
        const char* monoPaths[] = {cascadia.c_str(), consolas.c_str(), segoe.c_str()};

        fonts.regular = tryLoadFontChain(io, regularPaths, 2, baseSize, latinRanges);
        fonts.bold = tryLoadFontChain(io, boldPaths, 2, baseSize + 0.5f, latinRanges);
        fonts.monoBold = tryLoadFontChain(io, monoBoldPaths, 3, baseSize + 0.5f, latinRanges);
        fonts.monoSmall = tryLoadFontChain(io, monoPaths, 3, baseSize - 3.0f, latinRanges);
    }
#else
    const char* regularPaths[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/System/Library/Fonts/SFNS.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
    };
    const char* boldPaths[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
    };
    const char* monoBoldPaths[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
    };
    const char* monoPaths[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    };
    fonts.regular = tryLoadFontChain(io, regularPaths, 4, baseSize, latinRanges);
    fonts.bold = tryLoadFontChain(io, boldPaths, 2, baseSize + 0.5f, latinRanges);
    fonts.monoBold = tryLoadFontChain(io, monoBoldPaths, 2, baseSize + 0.5f, latinRanges);
    fonts.monoSmall = tryLoadFontChain(io, monoPaths, 2, baseSize - 3.0f, latinRanges);
#endif

    if (fonts.regular == nullptr) {
        fonts.regular = io.Fonts->AddFontDefault();
    }
    if (fonts.bold == nullptr) {
        fonts.bold = fonts.regular;
    }
    if (fonts.monoBold == nullptr) {
        fonts.monoBold = fonts.bold;
    }
    if (fonts.monoSmall == nullptr) {
        fonts.monoSmall = fonts.regular;
    }
    return fonts;
}

} // namespace arboris
