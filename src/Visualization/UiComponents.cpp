#include "Visualization/UiComponents.hpp"

namespace arboris {

bool styledButton(const char* label,
                  ButtonVariant variant,
                  const ThemeColors& colors,
                  const ImVec2& size) {
    ImVec4 bg = colors.buttonSecondary;
    ImVec4 hover = colors.buttonSecondaryHover;
    ImVec4 active = colors.buttonSecondaryActive;
    ImVec4 text = colors.buttonSecondaryText;

    switch (variant) {
    case ButtonVariant::Primary:
        bg = colors.buttonPrimary;
        hover = colors.buttonPrimaryHover;
        active = colors.buttonPrimaryActive;
        text = colors.buttonPrimaryText;
        break;
    case ButtonVariant::Secondary:
        break;
    case ButtonVariant::Danger:
        bg = colors.buttonDanger;
        hover = colors.buttonDangerHover;
        active = colors.buttonDangerActive;
        text = colors.buttonDangerText;
        break;
    case ButtonVariant::Success:
        bg = ImVec4(0.06f, 0.52f, 0.36f, 1.0f);
        hover = ImVec4(0.06f, 0.62f, 0.43f, 1.0f);
        active = ImVec4(0.04f, 0.44f, 0.30f, 1.0f);
        text = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
        break;
    case ButtonVariant::Ghost:
        bg = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        hover = colors.buttonSecondary;
        active = colors.buttonSecondaryHover;
        text = colors.buttonSecondaryText;
        break;
    }

    ImGui::PushStyleColor(ImGuiCol_Button, bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, active);
    ImGui::PushStyleColor(ImGuiCol_Text, text);
    const bool pressed = ImGui::Button(label, size);
    ImGui::PopStyleColor(4);
    return pressed;
}

bool beginSectionCard(const char* id,
                      const char* title,
                      const ThemeColors& colors,
                      const FontSet& fonts) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, colors.surfaceCard);
    ImGui::PushStyleColor(ImGuiCol_Border, colors.borderSubtle);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 10.0f));
    const bool open = ImGui::BeginChild(
        id, ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);

    if (open && title != nullptr && title[0] != '\0') {
        if (fonts.bold != nullptr) {
            ImGui::PushFont(fonts.bold);
        }
        ImGui::PushStyleColor(ImGuiCol_Text, colors.textPrimary);
        ImGui::TextUnformatted(title);
        ImGui::PopStyleColor();
        if (fonts.bold != nullptr) {
            ImGui::PopFont();
        }
        ImGui::Spacing();
    }
    return open;
}

void endSectionCard() {
    ImGui::EndChild();
}

void drawStatusPill(const char* text,
                    ImU32 accentColor,
                    const ThemeColors& colors,
                    const FontSet& fonts) {
    if (fonts.small != nullptr) {
        ImGui::PushFont(fonts.small);
    }
    const ImVec2 textSize = ImGui::CalcTextSize(text);
    const ImVec2 cursor = ImGui::GetCursorScreenPos();
    const float padX = 10.0f;
    const float padY = 4.0f;
    const ImVec2 pillSize(textSize.x + padX * 2.0f, textSize.y + padY * 2.0f);

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    drawList->AddRectFilled(
        cursor, ImVec2(cursor.x + pillSize.x, cursor.y + pillSize.y), colors.surfaceElevated, 99.0f);
    drawList->AddRect(
        cursor, ImVec2(cursor.x + pillSize.x, cursor.y + pillSize.y), accentColor, 99.0f, 0, 1.4f);

    const float dotR = 3.5f;
    drawList->AddCircleFilled(
        ImVec2(cursor.x + padX + 2.0f, cursor.y + pillSize.y * 0.5f), dotR, accentColor);

    ImGui::SetCursorScreenPos(ImVec2(cursor.x + padX + 8.0f, cursor.y + padY));
    ImGui::PushStyleColor(ImGuiCol_Text, colors.textPrimary);
    ImGui::TextUnformatted(text);
    ImGui::PopStyleColor();

    if (fonts.small != nullptr) {
        ImGui::PopFont();
    }
    ImGui::SetCursorScreenPos(cursor);
    ImGui::Dummy(ImVec2(pillSize.x + 8.0f, pillSize.y));
}

void drawFeedbackBanner(const std::string& message, bool isError, const ThemeColors& colors) {
    const ImVec4 bg = isError ? colors.bannerErrorBg : colors.bannerSuccessBg;
    const ImU32 accent = isError ? colors.stateImbalanced : colors.stateFound;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, bg);
    ImGui::PushStyleColor(ImGuiCol_Border, accent);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
    if (ImGui::BeginChild("##FeedbackBanner",
                          ImVec2(0.0f, 0.0f),
                          ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY)) {
        ImGui::PushStyleColor(ImGuiCol_Text, colors.textPrimary);
        ImGui::TextWrapped("%s", message.c_str());
        ImGui::PopStyleColor();
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);
}

void drawBrandIcon(ImDrawList* drawList,
                   const ImVec2& pos,
                   float size,
                   ImU32 accentColor,
                   ImU32 nodeColor) {
    const ImVec2 root(pos.x + size * 0.5f, pos.y + size * 0.24f);
    const ImVec2 left(pos.x + size * 0.22f, pos.y + size * 0.76f);
    const ImVec2 right(pos.x + size * 0.78f, pos.y + size * 0.76f);
    const float r = size * 0.16f;

    drawList->AddLine(root, left, accentColor, 2.0f);
    drawList->AddLine(root, right, accentColor, 2.0f);

    drawList->AddCircleFilled(root, r, accentColor);
    drawList->AddCircleFilled(left, r * 0.88f, nodeColor);
    drawList->AddCircle(left, r * 0.88f, accentColor, 16, 1.8f);
    drawList->AddCircleFilled(right, r * 0.88f, nodeColor);
    drawList->AddCircle(right, r * 0.88f, accentColor, 16, 1.8f);
}

} // namespace arboris
