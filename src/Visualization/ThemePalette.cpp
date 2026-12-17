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
    colors.stateComparing = hexToU32(0xF59E0B);
    colors.stateFound = hexToU32(0x10B981);
    colors.stateFrontier = hexToU32(0x06B6D4);
    colors.stateVisited = hexToU32(0x6366F1);
    colors.stateImbalanced = hexToU32(0xEF4444);
    colors.statePivot = hexToU32(0xA855F7);
    colors.stateRemoval = hexToU32(0xF43F5E);

    if (theme == ThemeKind::Light) {
        colors.windowBg = hexToU32(0xF1F5F9);
        colors.surfaceCard = hexToU32(0xFFFFFF);
        colors.surfaceElevated = hexToU32(0xF8FAFC);
        colors.borderSubtle = hexToU32(0xCBD5E1);
        colors.canvasBg = hexToU32(0xF8FAFC);
        colors.canvasGrid = hexToU32(0xE2E8F0);
        colors.dotGridColor = hexToU32(0xCBD5E1);
        colors.hudBg = hexToU32(0xFFFFFF, 238U);
        colors.shadowColor = hexToU32(0x0F172A, 28U);

        colors.textPrimary = hexToU32(0x0F172A);
        colors.textSecondary = hexToU32(0x475569);

        colors.nodeFill = hexToU32(0xFFFFFF);
        colors.nodeBorder = hexToU32(0x64748B);
        colors.edgeNormal = hexToU32(0x94A3B8);
        colors.accentPrimary = hexToU32(0x2563EB);

        colors.buttonPrimary = hexToVec4(0x2563EB);
        colors.buttonPrimaryHover = hexToVec4(0x1D4ED8);
        colors.buttonPrimaryActive = hexToVec4(0x1E40AF);
        colors.buttonPrimaryText = hexToVec4(0xFFFFFF);

        colors.buttonSecondary = hexToVec4(0xE2E8F0);
        colors.buttonSecondaryHover = hexToVec4(0xCBD5E1);
        colors.buttonSecondaryActive = hexToVec4(0x94A3B8);
        colors.buttonSecondaryText = hexToVec4(0x0F172A);

        colors.buttonDanger = hexToVec4(0xFEE2E2);
        colors.buttonDangerHover = hexToVec4(0xFECACA);
        colors.buttonDangerActive = hexToVec4(0xFCA5A5);
        colors.buttonDangerText = hexToVec4(0xB91C1C);

        colors.bannerSuccessBg = hexToVec4(0xDCFCE7);
        colors.bannerErrorBg = hexToVec4(0xFEE2E2);
        return colors;
    }

    colors.windowBg = hexToU32(0x0F172A);
    colors.surfaceCard = hexToU32(0x1E293B);
    colors.surfaceElevated = hexToU32(0x273549);
    colors.borderSubtle = hexToU32(0x334155);
    colors.canvasBg = hexToU32(0x0B0F19);
    colors.canvasGrid = hexToU32(0x171E2E);
    colors.dotGridColor = hexToU32(0x1E293B);
    colors.hudBg = hexToU32(0x111827, 232U);
    colors.shadowColor = hexToU32(0x000000, 95U);

    colors.textPrimary = hexToU32(0xF1F5F9);
    colors.textSecondary = hexToU32(0x94A3B8);

    colors.nodeFill = hexToU32(0x1E293B);
    colors.nodeBorder = hexToU32(0x64748B);
    colors.edgeNormal = hexToU32(0x475569);
    colors.accentPrimary = hexToU32(0x3B82F6);

    colors.buttonPrimary = hexToVec4(0x2563EB);
    colors.buttonPrimaryHover = hexToVec4(0x3B82F6);
    colors.buttonPrimaryActive = hexToVec4(0x1D4ED8);
    colors.buttonPrimaryText = hexToVec4(0xFFFFFF);

    colors.buttonSecondary = hexToVec4(0x273549);
    colors.buttonSecondaryHover = hexToVec4(0x334155);
    colors.buttonSecondaryActive = hexToVec4(0x475569);
    colors.buttonSecondaryText = hexToVec4(0xE2E8F0);

    colors.buttonDanger = hexToVec4(0x450A0A, 0.90f);
    colors.buttonDangerHover = hexToVec4(0x7F1D1D, 0.95f);
    colors.buttonDangerActive = hexToVec4(0x991B1B);
    colors.buttonDangerText = hexToVec4(0xFCA5A5);

    colors.bannerSuccessBg = hexToVec4(0x064E3B, 0.55f);
    colors.bannerErrorBg = hexToVec4(0x7F1D1D, 0.50f);
    return colors;
}

void applyImGuiTheme(ThemeKind theme) {
    ImGuiStyle& style = ImGui::GetStyle();
    const ThemeColors tokens = getThemeColors(theme);

    style.WindowRounding = 0.0f;
    style.ChildRounding = 10.0f;
    style.FrameRounding = 7.0f;
    style.PopupRounding = 10.0f;
    style.ScrollbarRounding = 8.0f;
    style.GrabRounding = 6.0f;
    style.WindowPadding = ImVec2(14.0f, 12.0f);
    style.FramePadding = ImVec2(10.0f, 7.0f);
    style.ItemSpacing = ImVec2(8.0f, 8.0f);
    style.WindowBorderSize = 1.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;
    style.ScrollbarSize = 10.0f;

    if (theme == ThemeKind::Light) {
        ImGui::StyleColorsLight(&style);
        style.Colors[ImGuiCol_WindowBg] = hexToVec4(0xF1F5F9);
        style.Colors[ImGuiCol_ChildBg] = hexToVec4(0xFFFFFF);
        style.Colors[ImGuiCol_PopupBg] = hexToVec4(0xFFFFFF);
        style.Colors[ImGuiCol_Border] = hexToVec4(0xCBD5E1);
        style.Colors[ImGuiCol_Text] = hexToVec4(0x0F172A);
        style.Colors[ImGuiCol_TextDisabled] = hexToVec4(0x475569);
        style.Colors[ImGuiCol_FrameBg] = hexToVec4(0xF8FAFC);
        style.Colors[ImGuiCol_FrameBgHovered] = hexToVec4(0xE2E8F0);
        style.Colors[ImGuiCol_FrameBgActive] = hexToVec4(0xDBEAFE);
        style.Colors[ImGuiCol_Button] = tokens.buttonSecondary;
        style.Colors[ImGuiCol_ButtonHovered] = tokens.buttonSecondaryHover;
        style.Colors[ImGuiCol_ButtonActive] = tokens.buttonSecondaryActive;
        style.Colors[ImGuiCol_Header] = hexToVec4(0xDBEAFE);
        style.Colors[ImGuiCol_HeaderHovered] = hexToVec4(0xBFDBFE);
        style.Colors[ImGuiCol_HeaderActive] = hexToVec4(0x93C5FD);
        style.Colors[ImGuiCol_CheckMark] = hexToVec4(0x2563EB);
        style.Colors[ImGuiCol_SliderGrab] = hexToVec4(0x2563EB);
        style.Colors[ImGuiCol_SliderGrabActive] = hexToVec4(0x1D4ED8);
        style.Colors[ImGuiCol_PlotHistogram] = hexToVec4(0x2563EB);
        return;
    }

    ImGui::StyleColorsDark(&style);
    style.Colors[ImGuiCol_WindowBg] = hexToVec4(0x0F172A);
    style.Colors[ImGuiCol_ChildBg] = hexToVec4(0x1E293B);
    style.Colors[ImGuiCol_PopupBg] = hexToVec4(0x1E293B);
    style.Colors[ImGuiCol_Border] = hexToVec4(0x334155);
    style.Colors[ImGuiCol_Text] = hexToVec4(0xF1F5F9);
    style.Colors[ImGuiCol_TextDisabled] = hexToVec4(0x94A3B8);
    style.Colors[ImGuiCol_FrameBg] = hexToVec4(0x0F172A);
    style.Colors[ImGuiCol_FrameBgHovered] = hexToVec4(0x1E293B);
    style.Colors[ImGuiCol_FrameBgActive] = hexToVec4(0x1E3A8A, 0.55f);
    style.Colors[ImGuiCol_Button] = tokens.buttonSecondary;
    style.Colors[ImGuiCol_ButtonHovered] = tokens.buttonSecondaryHover;
    style.Colors[ImGuiCol_ButtonActive] = tokens.buttonSecondaryActive;
    style.Colors[ImGuiCol_Header] = hexToVec4(0x1E3A8A, 0.65f);
    style.Colors[ImGuiCol_HeaderHovered] = hexToVec4(0x2563EB, 0.55f);
    style.Colors[ImGuiCol_HeaderActive] = hexToVec4(0x2563EB, 0.80f);
    style.Colors[ImGuiCol_CheckMark] = hexToVec4(0x3B82F6);
    style.Colors[ImGuiCol_SliderGrab] = hexToVec4(0x3B82F6);
    style.Colors[ImGuiCol_SliderGrabActive] = hexToVec4(0x60A5FA);
    style.Colors[ImGuiCol_PlotHistogram] = hexToVec4(0x3B82F6);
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

        const char* regularPaths[] = {segoe.c_str(), arial.c_str()};
        const char* boldPaths[] = {segoeBold.c_str(), arialBold.c_str()};

        fonts.regular = tryLoadFontChain(io, regularPaths, 2, baseSize, latinRanges);
        fonts.bold = tryLoadFontChain(io, boldPaths, 2, baseSize + 1.0f, latinRanges);
        fonts.small = tryLoadFontChain(io, regularPaths, 2, baseSize - 3.0f, latinRanges);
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
    fonts.regular = tryLoadFontChain(io, regularPaths, 4, baseSize, latinRanges);
    fonts.bold = tryLoadFontChain(io, boldPaths, 2, baseSize + 1.0f, latinRanges);
    fonts.small = tryLoadFontChain(io, regularPaths, 4, baseSize - 3.0f, latinRanges);
#endif

    if (fonts.regular == nullptr) {
        fonts.regular = io.Fonts->AddFontDefault();
    }
    if (fonts.bold == nullptr) {
        fonts.bold = fonts.regular;
    }
    if (fonts.small == nullptr) {
        fonts.small = fonts.regular;
    }
    return fonts;
}

} // namespace arboris
