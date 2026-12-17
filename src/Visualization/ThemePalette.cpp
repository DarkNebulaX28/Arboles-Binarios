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
        colors.canvasBg = hexToU32(0xFFFFFF);
        colors.canvasGrid = hexToU32(0xE2E8F0);
        colors.textPrimary = hexToU32(0x0F172A);
        colors.textSecondary = hexToU32(0x475569);
        colors.nodeFill = hexToU32(0xF8FAFC);
        colors.nodeBorder = hexToU32(0x64748B);
        colors.edgeNormal = hexToU32(0x94A3B8);
        colors.accentPrimary = hexToU32(0x2563EB);
        return colors;
    }

    colors.windowBg = hexToU32(0x111622);
    colors.canvasBg = hexToU32(0x0B0F19);
    colors.canvasGrid = hexToU32(0x171E2E);
    colors.textPrimary = hexToU32(0xE2E8F0);
    colors.textSecondary = hexToU32(0x94A3B8);
    colors.nodeFill = hexToU32(0x1E293B);
    colors.nodeBorder = hexToU32(0x64748B);
    colors.edgeNormal = hexToU32(0x475569);
    colors.accentPrimary = hexToU32(0x3B82F6);
    return colors;
}

void applyImGuiTheme(ThemeKind theme) {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 0.0f;
    style.ChildRounding = 6.0f;
    style.FrameRounding = 5.0f;
    style.PopupRounding = 6.0f;
    style.ScrollbarRounding = 6.0f;
    style.GrabRounding = 4.0f;
    style.FramePadding = ImVec2(8.0f, 5.0f);
    style.ItemSpacing = ImVec2(8.0f, 6.0f);
    style.WindowBorderSize = 1.0f;

    if (theme == ThemeKind::Light) {
        ImGui::StyleColorsLight(&style);
        style.Colors[ImGuiCol_WindowBg] = hexToVec4(0xF1F5F9);
        style.Colors[ImGuiCol_ChildBg] = hexToVec4(0xFFFFFF);
        style.Colors[ImGuiCol_PopupBg] = hexToVec4(0xFFFFFF);
        style.Colors[ImGuiCol_Border] = hexToVec4(0xCBD5E1);
        style.Colors[ImGuiCol_Text] = hexToVec4(0x0F172A);
        style.Colors[ImGuiCol_TextDisabled] = hexToVec4(0x475569);
        style.Colors[ImGuiCol_FrameBg] = hexToVec4(0xFFFFFF);
        style.Colors[ImGuiCol_FrameBgHovered] = hexToVec4(0xE2E8F0);
        style.Colors[ImGuiCol_Button] = hexToVec4(0x2563EB, 0.88f);
        style.Colors[ImGuiCol_ButtonHovered] = hexToVec4(0x1D4ED8);
        style.Colors[ImGuiCol_ButtonActive] = hexToVec4(0x1E40AF);
        style.Colors[ImGuiCol_Header] = hexToVec4(0xDBEAFE);
        return;
    }

    ImGui::StyleColorsDark(&style);
    style.Colors[ImGuiCol_WindowBg] = hexToVec4(0x111622);
    style.Colors[ImGuiCol_ChildBg] = hexToVec4(0x151C2C);
    style.Colors[ImGuiCol_PopupBg] = hexToVec4(0x151C2C);
    style.Colors[ImGuiCol_Border] = hexToVec4(0x283548);
    style.Colors[ImGuiCol_Text] = hexToVec4(0xE2E8F0);
    style.Colors[ImGuiCol_TextDisabled] = hexToVec4(0x94A3B8);
    style.Colors[ImGuiCol_FrameBg] = hexToVec4(0x1E293B);
    style.Colors[ImGuiCol_FrameBgHovered] = hexToVec4(0x334155);
    style.Colors[ImGuiCol_Button] = hexToVec4(0x3B82F6, 0.88f);
    style.Colors[ImGuiCol_ButtonHovered] = hexToVec4(0x2563EB);
    style.Colors[ImGuiCol_ButtonActive] = hexToVec4(0x1D4ED8);
    style.Colors[ImGuiCol_Header] = hexToVec4(0x1E3A8A, 0.65f);
}

void loadBestAvailableFont(float fontSize) {
    ImGuiIO& io = ImGui::GetIO();
    static const ImWchar latinRanges[] = {
        0x0020,
        0x00FF,
        0,
    };

#ifdef _WIN32
    const char* winDir = std::getenv("WINDIR");
    if (winDir != nullptr) {
        const std::string segoe = std::string(winDir) + "\\Fonts\\segoeui.ttf";
        if (fileExists(segoe)) {
            io.Fonts->AddFontFromFileTTF(segoe.c_str(), fontSize, nullptr, latinRanges);
            return;
        }
        const std::string arial = std::string(winDir) + "\\Fonts\\arial.ttf";
        if (fileExists(arial)) {
            io.Fonts->AddFontFromFileTTF(arial.c_str(), fontSize, nullptr, latinRanges);
            return;
        }
    }
#else
    const char* candidates[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/System/Library/Fonts/SFNS.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
    };
    for (const char* path : candidates) {
        if (fileExists(path)) {
            io.Fonts->AddFontFromFileTTF(path, fontSize, nullptr, latinRanges);
            return;
        }
    }
#endif

    io.Fonts->AddFontDefault();
}

} // namespace arboris
