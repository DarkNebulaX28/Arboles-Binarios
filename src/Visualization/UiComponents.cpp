#include "Visualization/UiComponents.hpp"

#include <cstdio>

namespace arboris {

namespace {

struct AnimSlot {
    ImGuiID id = 0;
    float value = 0.0f;
};

float& getAnimFloat(ImGuiID id, float initialValue = 0.0f) {
    static AnimSlot slots[64];
    static int count = 0;
    for (int i = 0; i < count; ++i) {
        if (slots[i].id == id) {
            return slots[i].value;
        }
    }
    if (count < 64) {
        slots[count].id = id;
        slots[count].value = initialValue;
        return slots[count++].value;
    }
    return slots[0].value;
}

float clamp01(float v) noexcept {
    if (v < 0.0f) {
        return 0.0f;
    }
    if (v > 1.0f) {
        return 1.0f;
    }
    return v;
}

ImVec4 lerpVec4(const ImVec4& a, const ImVec4& b, float t) noexcept {
    return ImVec4(a.x + (b.x - a.x) * t,
                  a.y + (b.y - a.y) * t,
                  a.z + (b.z - a.z) * t,
                  a.w + (b.w - a.w) * t);
}

ImU32 vec4ToU32(const ImVec4& c) noexcept {
    return IM_COL32(static_cast<int>(c.x * 255.0f),
                    static_cast<int>(c.y * 255.0f),
                    static_cast<int>(c.z * 255.0f),
                    static_cast<int>(c.w * 255.0f));
}

ImU32 withAlpha(ImU32 col, int alpha) noexcept {
    return (col & 0x00FFFFFFU) | (static_cast<ImU32>(alpha) << 24U);
}

void resolveButtonColors(ButtonVariant variant,
                         const ThemeColors& colors,
                         ImVec4& outBg,
                         ImVec4& outHover,
                         ImVec4& outActive,
                         ImVec4& outText) {
    outBg = colors.buttonSecondary;
    outHover = colors.buttonSecondaryHover;
    outActive = colors.buttonSecondaryActive;
    outText = colors.buttonSecondaryText;

    switch (variant) {
    case ButtonVariant::Primary:
        outBg = colors.buttonPrimary;
        outHover = colors.buttonPrimaryHover;
        outActive = colors.buttonPrimaryActive;
        outText = colors.buttonPrimaryText;
        break;
    case ButtonVariant::Secondary:
        break;
    case ButtonVariant::Danger:
        outBg = colors.buttonDanger;
        outHover = colors.buttonDangerHover;
        outActive = colors.buttonDangerActive;
        outText = colors.buttonDangerText;
        break;
    case ButtonVariant::Success:
        outBg = ImVec4(0.06f, 0.52f, 0.36f, 1.0f);
        outHover = ImVec4(0.06f, 0.62f, 0.43f, 1.0f);
        outActive = ImVec4(0.04f, 0.44f, 0.30f, 1.0f);
        outText = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
        break;
    case ButtonVariant::Ghost:
        outBg = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
        outHover = colors.buttonSecondary;
        outActive = colors.buttonSecondaryHover;
        outText = colors.buttonSecondaryText;
        break;
    }
}

}

void ToastState::show(const std::string& msg, ToastKind toastKind) {
    message = msg;
    kind = toastKind;
    duration = (toastKind == ToastKind::Error) ? 6.5f : (toastKind == ToastKind::Info ? 4.5f : 4.0f);
    timer = duration;
    visible = true;
}

void ToastState::update(float dt) {
    const float clampedDt = (dt > 0.05f) ? 0.05f : dt;
    if (visible) {
        timer -= clampedDt;
        if (timer <= 0.0f) {
            visible = false;
        }
        animT = clamp01(animT + clampedDt * 8.0f);
    } else {
        animT = clamp01(animT - clampedDt * 7.0f);
    }
}

void ToastState::dismiss() {
    visible = false;
    timer = 0.0f;
}

bool styledButton(const char* label,
                  ButtonVariant variant,
                  const ThemeColors& colors,
                  const ImVec2& size) {
    ImVec4 bg;
    ImVec4 hover;
    ImVec4 active;
    ImVec4 text;
    resolveButtonColors(variant, colors, bg, hover, active, text);

    const ImGuiID id = ImGui::GetID(label);
    float& hoverT = getAnimFloat(id, 0.0f);
    const ImVec4 currentBg = lerpVec4(bg, hover, hoverT);

    ImGui::PushStyleColor(ImGuiCol_Button, currentBg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, hover);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, active);
    ImGui::PushStyleColor(ImGuiCol_Text, text);
    const bool pressed = ImGui::Button(label, size);
    const float dt = ImGui::GetIO().DeltaTime;
    const float step = (dt > 0.05f ? 0.05f : dt) * 14.0f;
    hoverT = clamp01(hoverT + (ImGui::IsItemHovered() ? step : -step));
    ImGui::PopStyleColor(4);
    return pressed;
}

bool iconButton(const char* id,
                IconKind icon,
                ButtonVariant variant,
                const ThemeColors& colors,
                const ImVec2& size,
                const char* tooltip) {
    ImVec4 bg;
    ImVec4 hover;
    ImVec4 active;
    ImVec4 text;
    resolveButtonColors(variant, colors, bg, hover, active, text);

    const ImGuiID itemId = ImGui::GetID(id);
    float& hoverT = getAnimFloat(itemId, 0.0f);
    const ImVec4 currentBg = lerpVec4(bg, hover, hoverT);

    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const bool pressed = ImGui::InvisibleButton(id, size);
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();

    const float dt = ImGui::GetIO().DeltaTime;
    const float step = (dt > 0.05f ? 0.05f : dt) * 14.0f;
    hoverT = clamp01(hoverT + (hovered ? step : -step));

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec4 fill = held ? active : currentBg;
    if (fill.w > 0.01f) {
        drawList->AddRectFilled(
            pos, ImVec2(pos.x + size.x, pos.y + size.y), vec4ToU32(fill), 6.0f);
    }
    if (variant != ButtonVariant::Ghost && variant != ButtonVariant::Primary) {
        drawList->AddRect(pos,
                          ImVec2(pos.x + size.x, pos.y + size.y),
                          hovered ? colors.accentPrimary : colors.borderSubtle,
                          6.0f,
                          0,
                          1.0f);
    }

    const float iconSize = (size.x < size.y ? size.x : size.y) * 0.48f;
    const ImVec2 center(pos.x + size.x * 0.5f, pos.y + size.y * 0.5f);
    drawVectorIcon(drawList, icon, center, iconSize, vec4ToU32(text));

    if (hovered && tooltip != nullptr) {
        ImGui::SetTooltip("%s", tooltip);
    }
    return pressed;
}

bool circularIconButton(const char* id,
                        IconKind icon,
                        const ThemeColors& colors,
                        float diameter,
                        const char* tooltip) {
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const ImVec2 size(diameter, diameter);
    const bool pressed = ImGui::InvisibleButton(id, size);
    const bool hovered = ImGui::IsItemHovered();
    const bool held = ImGui::IsItemActive();

    const ImGuiID itemId = ImGui::GetID(id);
    float& hoverT = getAnimFloat(itemId, 0.0f);
    const float dt = ImGui::GetIO().DeltaTime;
    const float step = (dt > 0.05f ? 0.05f : dt) * 14.0f;
    hoverT = clamp01(hoverT + (hovered ? step : -step));

    const ImVec2 center(pos.x + diameter * 0.5f, pos.y + diameter * 0.5f);
    const float radius = diameter * 0.5f;
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    const int glowAlpha = static_cast<int>(28.0f + hoverT * 24.0f);
    drawList->AddCircleFilled(
        center, radius + 4.0f + hoverT * 2.0f, withAlpha(colors.accentPrimary, glowAlpha), 28);

    const ImVec4 fill = held ? colors.buttonPrimaryActive
                             : lerpVec4(colors.buttonPrimary, colors.buttonPrimaryHover, hoverT);
    drawList->AddCircleFilled(center, radius, vec4ToU32(fill), 28);
    drawVectorIcon(
        drawList, icon, center, diameter * 0.44f, vec4ToU32(colors.buttonPrimaryText));

    if (hovered && tooltip != nullptr) {
        ImGui::SetTooltip("%s", tooltip);
    }
    return pressed;
}

bool underlineTabs(const char* id,
                   const char* const* labels,
                   int count,
                   int& currentIndex,
                   const ThemeColors& colors,
                   const FontSet& fonts) {
    bool changed = false;
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 startPos = ImGui::GetCursorScreenPos();

    float tabXs[8]{};
    float tabWs[8]{};
    const float tabH = 34.0f;
    float curX = startPos.x;

    if (fonts.bold != nullptr) {
        ImGui::PushFont(fonts.bold);
    }

    for (int i = 0; i < count && i < 8; ++i) {
        const ImVec2 textSize = ImGui::CalcTextSize(labels[i]);
        const float w = textSize.x + 24.0f;
        tabXs[i] = curX;
        tabWs[i] = w;

        ImGui::SetCursorScreenPos(ImVec2(curX, startPos.y));
        char btnId[64];
        std::snprintf(btnId, sizeof(btnId), "%s_tab_%d", id, i);
        if (ImGui::InvisibleButton(btnId, ImVec2(w, tabH))) {
            if (currentIndex != i) {
                currentIndex = i;
                changed = true;
            }
        }
        const bool hovered = ImGui::IsItemHovered();
        const bool active = (currentIndex == i);

        const ImU32 txtCol = active ? colors.accentBright
                                    : (hovered ? colors.textPrimary : colors.textSecondary);
        drawList->AddText(ImVec2(curX + 12.0f, startPos.y + (tabH - textSize.y) * 0.5f - 1.0f),
                          txtCol,
                          labels[i]);
        curX += w + 8.0f;
    }

    if (fonts.bold != nullptr) {
        ImGui::PopFont();
    }

    const ImGuiID animId = ImGui::GetID(id);
    float& animIndex = getAnimFloat(animId, static_cast<float>(currentIndex));
    const float dt = ImGui::GetIO().DeltaTime;
    const float alpha = 1.0f - (1.0f / (1.0f + (dt > 0.05f ? 0.05f : dt) * 16.0f));
    animIndex += (static_cast<float>(currentIndex) - animIndex) * alpha;

    const int leftIdx = static_cast<int>(animIndex);
    const int rightIdx = (leftIdx + 1 < count) ? (leftIdx + 1) : leftIdx;
    const float frac = animIndex - static_cast<float>(leftIdx);
    const float lineX = tabXs[leftIdx] + (tabXs[rightIdx] - tabXs[leftIdx]) * frac;
    const float lineW = tabWs[leftIdx] + (tabWs[rightIdx] - tabWs[leftIdx]) * frac;

    drawList->AddRectFilled(ImVec2(lineX + 4.0f, startPos.y + tabH - 2.0f),
                            ImVec2(lineX + lineW - 4.0f, startPos.y + tabH),
                            colors.accentPrimary,
                            2.0f);

    ImGui::SetCursorScreenPos(startPos);
    ImGui::Dummy(ImVec2(curX - startPos.x, tabH));
    return changed;
}

bool sidebarTabs(const char* id,
                 const char* const* labels,
                 const IconKind* icons,
                 int count,
                 int& currentIndex,
                 const ThemeColors& colors,
                 const FontSet& fonts,
                 float width) {
    bool changed = false;
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float height = 36.0f;
    const float pad = 3.0f;
    const float segW = (width - pad * 2.0f) / static_cast<float>(count);

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    drawList->AddRectFilled(
        pos, ImVec2(pos.x + width, pos.y + height), colors.surfaceSunken, 8.0f);
    drawList->AddRect(
        pos, ImVec2(pos.x + width, pos.y + height), colors.borderSubtle, 8.0f, 0, 1.0f);

    const ImGuiID animId = ImGui::GetID(id);
    float& animIdx = getAnimFloat(animId, static_cast<float>(currentIndex));
    const float dt = ImGui::GetIO().DeltaTime;
    const float blend = 1.0f - (1.0f / (1.0f + (dt > 0.05f ? 0.05f : dt) * 16.0f));
    animIdx += (static_cast<float>(currentIndex) - animIdx) * blend;

    const float pillX = pos.x + pad + animIdx * segW;
    drawList->AddRectFilled(ImVec2(pillX, pos.y + pad),
                            ImVec2(pillX + segW, pos.y + height - pad),
                            colors.surfaceElevated,
                            6.0f);
    drawList->AddRectFilled(ImVec2(pillX + 8.0f, pos.y + height - pad - 2.0f),
                            ImVec2(pillX + segW - 8.0f, pos.y + height - pad),
                            colors.accentPrimary,
                            2.0f);

    if (fonts.monoSmall != nullptr) {
        ImGui::PushFont(fonts.monoSmall);
    }

    for (int i = 0; i < count; ++i) {
        const float cellX = pos.x + pad + static_cast<float>(i) * segW;
        ImGui::SetCursorScreenPos(ImVec2(cellX, pos.y + pad));
        char tabId[64];
        std::snprintf(tabId, sizeof(tabId), "%s_%d", id, i);
        if (ImGui::InvisibleButton(tabId, ImVec2(segW, height - pad * 2.0f))) {
            if (currentIndex != i) {
                currentIndex = i;
                changed = true;
            }
        }
        const bool active = (currentIndex == i);
        const bool hovered = ImGui::IsItemHovered();
        const ImU32 fg = active ? colors.accentBright
                                : (hovered ? colors.textPrimary : colors.textSecondary);

        const ImVec2 txtSize = ImGui::CalcTextSize(labels[i]);
        const float iconSz = 13.0f;
        const float contentW = iconSz + 5.0f + txtSize.x;
        const float startX = cellX + (segW - contentW) * 0.5f;
        const float midY = pos.y + height * 0.5f;

        drawVectorIcon(drawList, icons[i], ImVec2(startX + iconSz * 0.5f, midY), iconSz, fg);
        drawList->AddText(ImVec2(startX + iconSz + 5.0f, midY - txtSize.y * 0.5f), fg, labels[i]);
    }

    if (fonts.monoSmall != nullptr) {
        ImGui::PopFont();
    }

    ImGui::SetCursorScreenPos(pos);
    ImGui::Dummy(ImVec2(width, height));
    return changed;
}

bool speedPillSelector(const char* id,
                       const char* const* labels,
                       const float* speeds,
                       int count,
                       float& currentSpeed,
                       const ThemeColors& colors,
                       const FontSet& fonts) {
    bool changed = false;
    int selectedIdx = 1;
    for (int i = 0; i < count; ++i) {
        if (currentSpeed >= speeds[i] - 0.05f && currentSpeed <= speeds[i] + 0.05f) {
            selectedIdx = i;
            break;
        }
    }

    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float segW = 40.0f;
    const float height = 30.0f;
    const float pad = 2.0f;
    const float totalW = segW * static_cast<float>(count) + pad * 2.0f;

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    drawList->AddRectFilled(
        pos, ImVec2(pos.x + totalW, pos.y + height), colors.surfaceSunken, 7.0f);
    drawList->AddRect(
        pos, ImVec2(pos.x + totalW, pos.y + height), colors.borderSubtle, 7.0f, 0, 1.0f);

    const ImGuiID animId = ImGui::GetID(id);
    float& animIdx = getAnimFloat(animId, static_cast<float>(selectedIdx));
    const float dt = ImGui::GetIO().DeltaTime;
    const float blend = 1.0f - (1.0f / (1.0f + (dt > 0.05f ? 0.05f : dt) * 16.0f));
    animIdx += (static_cast<float>(selectedIdx) - animIdx) * blend;

    const float pillX = pos.x + pad + animIdx * segW;
    drawList->AddRectFilled(ImVec2(pillX, pos.y + pad),
                            ImVec2(pillX + segW, pos.y + height - pad),
                            colors.surfaceElevated,
                            5.0f);

    if (fonts.monoSmall != nullptr) {
        ImGui::PushFont(fonts.monoSmall);
    }

    for (int i = 0; i < count; ++i) {
        const float cellX = pos.x + pad + static_cast<float>(i) * segW;
        ImGui::SetCursorScreenPos(ImVec2(cellX, pos.y + pad));
        char btnId[64];
        std::snprintf(btnId, sizeof(btnId), "%s_spd_%d", id, i);
        if (ImGui::InvisibleButton(btnId, ImVec2(segW, height - pad * 2.0f))) {
            currentSpeed = speeds[i];
            selectedIdx = i;
            changed = true;
        }
        const bool active = (selectedIdx == i);
        const ImVec2 txtSize = ImGui::CalcTextSize(labels[i]);
        drawList->AddText(ImVec2(cellX + (segW - txtSize.x) * 0.5f,
                                 pos.y + (height - txtSize.y) * 0.5f),
                          active ? colors.accentBright : colors.textSecondary,
                          labels[i]);
    }

    if (fonts.monoSmall != nullptr) {
        ImGui::PopFont();
    }

    ImGui::SetCursorScreenPos(pos);
    ImGui::Dummy(ImVec2(totalW, height));
    return changed;
}

void drawValueChips(const char* label,
                    const DynamicArray<int>& values,
                    ImU32 accentColor,
                    bool tintedStyle,
                    const ThemeColors& colors,
                    const FontSet& fonts,
                    std::size_t maxChips) {
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    if (fonts.monoSmall != nullptr) {
        ImGui::PushFont(fonts.monoSmall);
    }

    ImGui::PushStyleColor(ImGuiCol_Text, tintedStyle ? accentColor : colors.textSecondary);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();
    ImGui::SameLine(0.0f, 8.0f);

    if (values.isEmpty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
        ImGui::TextUnformatted("—");
        ImGui::PopStyleColor();
        if (fonts.monoSmall != nullptr) {
            ImGui::PopFont();
        }
        return;
    }

    const std::size_t limit = (values.size() < maxChips) ? values.size() : maxChips;
    for (std::size_t i = 0; i < limit; ++i) {
        char buf[24];
        std::snprintf(buf, sizeof(buf), "%d", values[i]);
        const ImVec2 txtSize = ImGui::CalcTextSize(buf);
        const ImVec2 pos = ImGui::GetCursorScreenPos();
        const float w = txtSize.x + 12.0f;
        const float h = txtSize.y + 6.0f;

        const ImU32 bg = tintedStyle ? withAlpha(accentColor, 26) : colors.surfaceCard;
        const ImU32 border = tintedStyle ? withAlpha(accentColor, 115) : colors.borderSubtle;
        const ImU32 fg = tintedStyle ? accentColor : colors.textPrimary;

        drawList->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + h), bg, 5.0f);
        drawList->AddRect(pos, ImVec2(pos.x + w, pos.y + h), border, 5.0f, 0, 1.0f);
        drawList->AddText(ImVec2(pos.x + 6.0f, pos.y + 3.0f), fg, buf);

        ImGui::Dummy(ImVec2(w, h));
        if (i + 1 < limit || values.size() > maxChips) {
            ImGui::SameLine(0.0f, 4.0f);
        }
    }

    if (values.size() > maxChips) {
        ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
        ImGui::Text("+%zu", values.size() - maxChips);
        ImGui::PopStyleColor();
    }

    if (fonts.monoSmall != nullptr) {
        ImGui::PopFont();
    }
}

void renderToastOverlay(ToastState& toast,
                        const ImVec2& canvasPos,
                        const ImVec2& canvasSize,
                        const ThemeColors& colors,
                        const FontSet& fonts) {
    if (toast.animT <= 0.01f || toast.message.empty()) {
        return;
    }

    if (fonts.monoSmall != nullptr) {
        ImGui::PushFont(fonts.monoSmall);
    }

    const ImVec2 txtSize = ImGui::CalcTextSize(toast.message.c_str());
    const float maxW = canvasSize.x * 0.72f;
    const float pillW = (txtSize.x + 68.0f < maxW) ? (txtSize.x + 68.0f) : maxW;
    const float pillH = 34.0f;

    const float slideOffset = (1.0f - toast.animT) * -14.0f;
    const ImVec2 pos(canvasPos.x + (canvasSize.x - pillW) * 0.5f,
                     canvasPos.y + 14.0f + slideOffset);

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const int alphaBg = static_cast<int>(242.0f * toast.animT);
    const int alphaFg = static_cast<int>(255.0f * toast.animT);
    ImU32 accent = colors.stateComparing;
    IconKind icon = IconKind::Alert;
    if (toast.kind == ToastKind::Error) {
        accent = colors.stateImbalanced;
        icon = IconKind::Alert;
    } else if (toast.kind == ToastKind::Success) {
        accent = colors.stateFound;
        icon = IconKind::Check;
    }

    const ImU32 bgColor =
        (toast.kind == ToastKind::Error) ? withAlpha(IM_COL32(55, 18, 24, 255), alphaBg) : withAlpha(colors.hudBg, alphaBg);

    drawList->AddRectFilled(pos, ImVec2(pos.x + pillW, pos.y + pillH), bgColor, 8.0f);
    drawList->AddRect(
        pos, ImVec2(pos.x + pillW, pos.y + pillH), withAlpha(accent, static_cast<int>(170 * toast.animT)), 8.0f, 0, 1.2f);
    drawVectorIcon(
        drawList, icon, ImVec2(pos.x + 17.0f, pos.y + pillH * 0.5f), 14.0f, withAlpha(accent, alphaFg));

    const ImU32 textCol =
        (toast.kind == ToastKind::Error) ? withAlpha(IM_COL32(254, 205, 211, 255), alphaFg) : withAlpha(colors.textPrimary, alphaFg);
    drawList->PushClipRect(ImVec2(pos.x + 30.0f, pos.y), ImVec2(pos.x + pillW - 32.0f, pos.y + pillH), true);
    drawList->AddText(ImVec2(pos.x + 32.0f, pos.y + (pillH - txtSize.y) * 0.5f),
                      textCol,
                      toast.message.c_str());
    drawList->PopClipRect();

    const ImVec2 closePos(pos.x + pillW - 26.0f, pos.y + (pillH - 20.0f) * 0.5f);
    ImGui::SetCursorScreenPos(closePos);
    if (ImGui::InvisibleButton("##DismissToastBtn", ImVec2(20.0f, 20.0f))) {
        toast.dismiss();
    }
    const bool closeHovered = ImGui::IsItemHovered();
    drawVectorIcon(drawList,
                   IconKind::Close,
                   ImVec2(closePos.x + 10.0f, closePos.y + 10.0f),
                   10.0f,
                   withAlpha(closeHovered ? colors.textPrimary : colors.textSecondary, alphaFg));

    if (fonts.monoSmall != nullptr) {
        ImGui::PopFont();
    }
}

void drawStatusPill(const char* text,
                    ImU32 accentColor,
                    const ThemeColors& colors,
                    const FontSet& fonts) {
    if (fonts.monoSmall != nullptr) {
        ImGui::PushFont(fonts.monoSmall);
    }
    const ImVec2 textSize = ImGui::CalcTextSize(text);
    const ImVec2 cursor = ImGui::GetCursorScreenPos();
    const float padX = 10.0f;
    const float padY = 5.0f;
    const ImVec2 pillSize(textSize.x + padX * 2.0f + 10.0f, textSize.y + padY * 2.0f);

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    drawList->AddRectFilled(
        cursor, ImVec2(cursor.x + pillSize.x, cursor.y + pillSize.y), withAlpha(accentColor, 26), 99.0f);
    drawList->AddRect(
        cursor, ImVec2(cursor.x + pillSize.x, cursor.y + pillSize.y), withAlpha(accentColor, 95), 99.0f, 0, 1.0f);
    drawList->AddCircleFilled(
        ImVec2(cursor.x + padX + 2.0f, cursor.y + pillSize.y * 0.5f), 3.4f, accentColor);

    drawList->AddText(ImVec2(cursor.x + padX + 10.0f, cursor.y + padY),
                      colors.accentBright,
                      text);

    if (fonts.monoSmall != nullptr) {
        ImGui::PopFont();
    }
    ImGui::SetCursorScreenPos(cursor);
    ImGui::Dummy(pillSize);
}

void drawBrandBadge(ImDrawList* drawList,
                    const ImVec2& pos,
                    float size,
                    const ThemeColors& colors) {
    const float rad = size * 0.22f;
    drawList->AddRectFilled(
        pos, ImVec2(pos.x + size, pos.y + size), IM_COL32(11, 13, 17, 255), rad);
    drawList->AddRect(
        pos, ImVec2(pos.x + size, pos.y + size), withAlpha(colors.accentPrimary, 145), rad, 0, 1.2f);

    const ImVec2 root(pos.x + size * 0.50f, pos.y + size * 0.29f);
    const ImVec2 midL(pos.x + size * 0.30f, pos.y + size * 0.55f);
    const ImVec2 midR(pos.x + size * 0.70f, pos.y + size * 0.55f);
    const ImVec2 dia(pos.x + size * 0.50f, pos.y + size * 0.55f);

    const ImVec2 leaf1(pos.x + size * 0.19f, pos.y + size * 0.79f);
    const ImVec2 leaf2(pos.x + size * 0.39f, pos.y + size * 0.79f);
    const ImVec2 leaf3(pos.x + size * 0.61f, pos.y + size * 0.79f);
    const ImVec2 leaf4(pos.x + size * 0.81f, pos.y + size * 0.79f);

    const ImU32 emerald = IM_COL32(16, 185, 129, 255);
    const ImU32 cyan = IM_COL32(6, 182, 212, 255);
    const ImU32 amber = IM_COL32(245, 158, 11, 255);

    const float branchW = (size * 0.065f > 1.2f) ? (size * 0.065f) : 1.2f;
    drawList->AddLine(midL, leaf1, cyan, branchW);
    drawList->AddLine(midL, leaf2, cyan, branchW);
    drawList->AddLine(midR, leaf3, cyan, branchW);
    drawList->AddLine(midR, leaf4, cyan, branchW);

    drawList->AddLine(root, midL, emerald, branchW * 1.1f);
    drawList->AddLine(root, midR, emerald, branchW * 1.1f);
    drawList->AddLine(midL, midR, emerald, branchW);

    drawList->PathClear();
    drawList->PathArcTo(root, size * 0.155f, -2.55f, -0.58f, 10);
    drawList->PathStroke(amber, 0, branchW * 0.85f);

    const float rRoot = size * 0.095f;
    const float rMid = size * 0.080f;
    const float rLeaf = size * 0.060f;
    drawList->AddCircleFilled(root, rRoot, emerald, 16);
    drawList->AddCircleFilled(root, rRoot * 0.45f, IM_COL32(11, 13, 17, 255), 12);
    drawList->AddCircleFilled(midL, rMid, emerald, 16);
    drawList->AddCircleFilled(midL, rMid * 0.42f, IM_COL32(11, 13, 17, 255), 12);
    drawList->AddCircleFilled(midR, rMid, emerald, 16);
    drawList->AddCircleFilled(midR, rMid * 0.42f, IM_COL32(11, 13, 17, 255), 12);

    const float dR = size * 0.068f;
    drawList->AddQuadFilled(ImVec2(dia.x, dia.y - dR),
                            ImVec2(dia.x + dR, dia.y),
                            ImVec2(dia.x, dia.y + dR),
                            ImVec2(dia.x - dR, dia.y),
                            amber);

    drawList->AddCircleFilled(leaf1, rLeaf, cyan, 12);
    drawList->AddCircleFilled(leaf2, rLeaf, cyan, 12);
    drawList->AddCircleFilled(leaf3, rLeaf, cyan, 12);
    drawList->AddCircleFilled(leaf4, rLeaf, cyan, 12);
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

}
