#include "Visualization/UiIcons.hpp"

#include <cmath>

namespace arboris {

void drawVectorIcon(ImDrawList* drawList,
                    IconKind icon,
                    const ImVec2& center,
                    float size,
                    ImU32 color) {
    const float r = size * 0.5f;
    const float stroke = (size >= 16.0f) ? 1.6f : 1.35f;

    switch (icon) {
    case IconKind::Play: {
        const ImVec2 p1(center.x - r * 0.42f, center.y - r * 0.58f);
        const ImVec2 p2(center.x + r * 0.62f, center.y);
        const ImVec2 p3(center.x - r * 0.42f, center.y + r * 0.58f);
        drawList->AddTriangleFilled(p1, p2, p3, color);
        break;
    }
    case IconKind::Pause: {
        const float barW = r * 0.30f;
        const float barH = r * 1.10f;
        drawList->AddRectFilled(ImVec2(center.x - r * 0.45f, center.y - barH * 0.5f),
                                ImVec2(center.x - r * 0.45f + barW, center.y + barH * 0.5f),
                                color,
                                1.0f);
        drawList->AddRectFilled(ImVec2(center.x + r * 0.15f, center.y - barH * 0.5f),
                                ImVec2(center.x + r * 0.15f + barW, center.y + barH * 0.5f),
                                color,
                                1.0f);
        break;
    }
    case IconKind::SkipBack: {
        drawList->AddRectFilled(ImVec2(center.x - r * 0.58f, center.y - r * 0.52f),
                                ImVec2(center.x - r * 0.38f, center.y + r * 0.52f),
                                color);
        drawList->AddTriangleFilled(ImVec2(center.x + r * 0.54f, center.y - r * 0.52f),
                                    ImVec2(center.x - r * 0.24f, center.y),
                                    ImVec2(center.x + r * 0.54f, center.y + r * 0.52f),
                                    color);
        break;
    }
    case IconKind::StepBack: {
        drawList->AddLine(ImVec2(center.x + r * 0.28f, center.y - r * 0.50f),
                          ImVec2(center.x - r * 0.28f, center.y),
                          color,
                          stroke);
        drawList->AddLine(ImVec2(center.x - r * 0.28f, center.y),
                          ImVec2(center.x + r * 0.28f, center.y + r * 0.50f),
                          color,
                          stroke);
        break;
    }
    case IconKind::StepForward: {
        drawList->AddLine(ImVec2(center.x - r * 0.28f, center.y - r * 0.50f),
                          ImVec2(center.x + r * 0.28f, center.y),
                          color,
                          stroke);
        drawList->AddLine(ImVec2(center.x + r * 0.28f, center.y),
                          ImVec2(center.x - r * 0.28f, center.y + r * 0.50f),
                          color,
                          stroke);
        break;
    }
    case IconKind::SkipForward: {
        drawList->AddTriangleFilled(ImVec2(center.x - r * 0.54f, center.y - r * 0.52f),
                                    ImVec2(center.x + r * 0.24f, center.y),
                                    ImVec2(center.x - r * 0.54f, center.y + r * 0.52f),
                                    color);
        drawList->AddRectFilled(ImVec2(center.x + r * 0.38f, center.y - r * 0.52f),
                                ImVec2(center.x + r * 0.58f, center.y + r * 0.52f),
                                color);
        break;
    }
    case IconKind::Plus: {
        drawList->AddLine(
            ImVec2(center.x - r * 0.55f, center.y), ImVec2(center.x + r * 0.55f, center.y), color, stroke);
        drawList->AddLine(
            ImVec2(center.x, center.y - r * 0.55f), ImVec2(center.x, center.y + r * 0.55f), color, stroke);
        break;
    }
    case IconKind::Minus: {
        drawList->AddLine(
            ImVec2(center.x - r * 0.55f, center.y), ImVec2(center.x + r * 0.55f, center.y), color, stroke);
        break;
    }
    case IconKind::Trash: {
        drawList->AddLine(ImVec2(center.x - r * 0.62f, center.y - r * 0.42f),
                          ImVec2(center.x + r * 0.62f, center.y - r * 0.42f),
                          color,
                          stroke);
        drawList->AddRect(ImVec2(center.x - r * 0.22f, center.y - r * 0.68f),
                          ImVec2(center.x + r * 0.22f, center.y - r * 0.42f),
                          color,
                          1.0f,
                          0,
                          stroke);
        drawList->AddRect(ImVec2(center.x - r * 0.44f, center.y - r * 0.42f),
                          ImVec2(center.x + r * 0.44f, center.y + r * 0.64f),
                          color,
                          2.0f,
                          0,
                          stroke);
        drawList->AddLine(ImVec2(center.x - r * 0.16f, center.y - r * 0.14f),
                          ImVec2(center.x - r * 0.16f, center.y + r * 0.38f),
                          color,
                          stroke * 0.85f);
        drawList->AddLine(ImVec2(center.x + r * 0.16f, center.y - r * 0.14f),
                          ImVec2(center.x + r * 0.16f, center.y + r * 0.38f),
                          color,
                          stroke * 0.85f);
        break;
    }
    case IconKind::Search: {
        const ImVec2 c(center.x - r * 0.14f, center.y - r * 0.14f);
        drawList->AddCircle(c, r * 0.45f, color, 20, stroke);
        drawList->AddLine(ImVec2(c.x + r * 0.32f, c.y + r * 0.32f),
                          ImVec2(center.x + r * 0.65f, center.y + r * 0.65f),
                          color,
                          stroke);
        break;
    }
    case IconKind::Crosshair: {
        drawList->AddCircle(center, r * 0.48f, color, 20, stroke);
        drawList->AddLine(
            ImVec2(center.x - r * 0.78f, center.y), ImVec2(center.x - r * 0.25f, center.y), color, stroke);
        drawList->AddLine(
            ImVec2(center.x + r * 0.25f, center.y), ImVec2(center.x + r * 0.78f, center.y), color, stroke);
        drawList->AddLine(
            ImVec2(center.x, center.y - r * 0.78f), ImVec2(center.x, center.y - r * 0.25f), color, stroke);
        drawList->AddLine(
            ImVec2(center.x, center.y + r * 0.25f), ImVec2(center.x, center.y + r * 0.78f), color, stroke);
        break;
    }
    case IconKind::Sun: {
        drawList->AddCircle(center, r * 0.36f, color, 16, stroke);
        for (int i = 0; i < 8; ++i) {
            const float ang = static_cast<float>(i) * 0.785398f;
            const float cs = std::cos(ang);
            const float sn = std::sin(ang);
            drawList->AddLine(ImVec2(center.x + cs * r * 0.56f, center.y + sn * r * 0.56f),
                              ImVec2(center.x + cs * r * 0.78f, center.y + sn * r * 0.78f),
                              color,
                              stroke);
        }
        break;
    }
    case IconKind::Moon: {
        drawList->PathClear();
        drawList->PathArcTo(center, r * 0.60f, 0.7f, 4.9f, 16);
        drawList->PathStroke(color, 0, stroke);
        drawList->PathClear();
        drawList->PathArcTo(
            ImVec2(center.x + r * 0.24f, center.y - r * 0.14f), r * 0.44f, 1.4f, 4.4f, 14);
        drawList->PathStroke(color, 0, stroke);
        break;
    }
    case IconKind::Help: {
        drawList->AddCircle(center, r * 0.72f, color, 20, stroke);
        drawList->PathClear();
        drawList->PathArcTo(
            ImVec2(center.x, center.y - r * 0.16f), r * 0.24f, 3.14f, 6.6f, 12);
        drawList->PathStroke(color, 0, stroke);
        drawList->AddCircleFilled(ImVec2(center.x, center.y + r * 0.34f), 1.3f, color);
        break;
    }
    case IconKind::Build: {
        drawList->AddCircle(center, r * 0.66f, color, 20, stroke);
        drawList->AddLine(
            ImVec2(center.x - r * 0.32f, center.y), ImVec2(center.x + r * 0.32f, center.y), color, stroke);
        drawList->AddLine(
            ImVec2(center.x, center.y - r * 0.32f), ImVec2(center.x, center.y + r * 0.32f), color, stroke);
        break;
    }
    case IconKind::Explore: {
        drawList->AddCircle(center, r * 0.66f, color, 20, stroke);
        drawList->AddTriangleFilled(ImVec2(center.x - r * 0.14f, center.y - r * 0.14f),
                                    ImVec2(center.x + r * 0.34f, center.y - r * 0.34f),
                                    ImVec2(center.x + r * 0.14f, center.y + r * 0.14f),
                                    color);
        drawList->AddTriangle(ImVec2(center.x - r * 0.14f, center.y - r * 0.14f),
                              ImVec2(center.x - r * 0.34f, center.y + r * 0.34f),
                              ImVec2(center.x + r * 0.14f, center.y + r * 0.14f),
                              color,
                              1.2f);
        break;
    }
    case IconKind::Folder: {
        drawList->AddRect(ImVec2(center.x - r * 0.68f, center.y - r * 0.44f),
                          ImVec2(center.x + r * 0.68f, center.y + r * 0.52f),
                          color,
                          2.0f,
                          0,
                          stroke);
        drawList->AddLine(ImVec2(center.x - r * 0.68f, center.y - r * 0.18f),
                          ImVec2(center.x + r * 0.68f, center.y - r * 0.18f),
                          color,
                          stroke);
        break;
    }
    case IconKind::Close: {
        drawList->AddLine(ImVec2(center.x - r * 0.48f, center.y - r * 0.48f),
                          ImVec2(center.x + r * 0.48f, center.y + r * 0.48f),
                          color,
                          stroke);
        drawList->AddLine(ImVec2(center.x + r * 0.48f, center.y - r * 0.48f),
                          ImVec2(center.x - r * 0.48f, center.y + r * 0.48f),
                          color,
                          stroke);
        break;
    }
    case IconKind::Check: {
        drawList->AddLine(ImVec2(center.x - r * 0.48f, center.y + r * 0.04f),
                          ImVec2(center.x - r * 0.12f, center.y + r * 0.42f),
                          color,
                          stroke);
        drawList->AddLine(ImVec2(center.x - r * 0.12f, center.y + r * 0.42f),
                          ImVec2(center.x + r * 0.52f, center.y - r * 0.38f),
                          color,
                          stroke);
        break;
    }
    case IconKind::Alert: {
        drawList->AddCircle(center, r * 0.68f, color, 20, stroke);
        drawList->AddLine(
            ImVec2(center.x, center.y - r * 0.32f), ImVec2(center.x, center.y + r * 0.12f), color, stroke);
        drawList->AddCircleFilled(ImVec2(center.x, center.y + r * 0.36f), 1.3f, color);
        break;
    }
    case IconKind::Undo: {
        drawList->PathClear();
        drawList->PathArcTo(ImVec2(center.x + r * 0.08f, center.y + r * 0.12f), r * 0.48f, -2.5f, 0.7f, 14);
        drawList->PathStroke(color, 0, stroke);
        drawList->AddTriangleFilled(ImVec2(center.x - r * 0.64f, center.y - r * 0.18f),
                                    ImVec2(center.x - r * 0.22f, center.y - r * 0.48f),
                                    ImVec2(center.x - r * 0.22f, center.y + r * 0.12f),
                                    color);
        break;
    }
    case IconKind::Redo: {
        drawList->PathClear();
        drawList->PathArcTo(ImVec2(center.x - r * 0.08f, center.y + r * 0.12f), r * 0.48f, 2.4f, 5.6f, 14);
        drawList->PathStroke(color, 0, stroke);
        drawList->AddTriangleFilled(ImVec2(center.x + r * 0.64f, center.y - r * 0.18f),
                                    ImVec2(center.x + r * 0.22f, center.y - r * 0.48f),
                                    ImVec2(center.x + r * 0.22f, center.y + r * 0.12f),
                                    color);
        break;
    }
    case IconKind::SplitView: {
        drawList->AddRect(ImVec2(center.x - r * 0.72f, center.y - r * 0.54f),
                          ImVec2(center.x + r * 0.72f, center.y + r * 0.54f),
                          color,
                          2.0f,
                          0,
                          stroke);
        drawList->AddLine(ImVec2(center.x, center.y - r * 0.54f),
                          ImVec2(center.x, center.y + r * 0.54f),
                          color,
                          stroke);
        break;
    }
    case IconKind::Code: {
        drawList->AddLine(ImVec2(center.x - r * 0.30f, center.y - r * 0.38f),
                          ImVec2(center.x - r * 0.66f, center.y),
                          color,
                          stroke);
        drawList->AddLine(ImVec2(center.x - r * 0.66f, center.y),
                          ImVec2(center.x - r * 0.30f, center.y + r * 0.38f),
                          color,
                          stroke);
        drawList->AddLine(ImVec2(center.x + r * 0.30f, center.y - r * 0.38f),
                          ImVec2(center.x + r * 0.66f, center.y),
                          color,
                          stroke);
        drawList->AddLine(ImVec2(center.x + r * 0.66f, center.y),
                          ImVec2(center.x + r * 0.30f, center.y + r * 0.38f),
                          color,
                          stroke);
        drawList->AddLine(ImVec2(center.x + r * 0.12f, center.y - r * 0.44f),
                          ImVec2(center.x - r * 0.12f, center.y + r * 0.44f),
                          color,
                          stroke * 0.9f);
        break;
    }
    case IconKind::Terminal: {
        drawList->AddRect(ImVec2(center.x - r * 0.72f, center.y - r * 0.54f),
                          ImVec2(center.x + r * 0.72f, center.y + r * 0.54f),
                          color,
                          2.0f,
                          0,
                          stroke);
        drawList->AddLine(ImVec2(center.x - r * 0.44f, center.y - r * 0.22f),
                          ImVec2(center.x - r * 0.16f, center.y),
                          color,
                          stroke);
        drawList->AddLine(ImVec2(center.x - r * 0.16f, center.y),
                          ImVec2(center.x - r * 0.44f, center.y + r * 0.22f),
                          color,
                          stroke);
        drawList->AddLine(ImVec2(center.x + r * 0.04f, center.y + r * 0.22f),
                          ImVec2(center.x + r * 0.44f, center.y + r * 0.22f),
                          color,
                          stroke);
        break;
    }
    case IconKind::Download: {
        drawList->AddLine(ImVec2(center.x, center.y - r * 0.56f),
                          ImVec2(center.x, center.y + r * 0.24f),
                          color,
                          stroke);
        drawList->AddLine(ImVec2(center.x - r * 0.32f, center.y - r * 0.04f),
                          ImVec2(center.x, center.y + r * 0.26f),
                          color,
                          stroke);
        drawList->AddLine(ImVec2(center.x + r * 0.32f, center.y - r * 0.04f),
                          ImVec2(center.x, center.y + r * 0.26f),
                          color,
                          stroke);
        drawList->AddLine(ImVec2(center.x - r * 0.56f, center.y + r * 0.54f),
                          ImVec2(center.x + r * 0.56f, center.y + r * 0.54f),
                          color,
                          stroke);
        break;
    }
    case IconKind::Route: {
        drawList->AddCircle(ImVec2(center.x - r * 0.42f, center.y + r * 0.36f), r * 0.22f, color, 12, stroke);
        drawList->AddCircle(ImVec2(center.x + r * 0.42f, center.y - r * 0.36f), r * 0.22f, color, 12, stroke);
        drawList->AddBezierCubic(ImVec2(center.x - r * 0.22f, center.y + r * 0.30f),
                                 ImVec2(center.x + r * 0.20f, center.y + r * 0.30f),
                                 ImVec2(center.x - r * 0.20f, center.y - r * 0.30f),
                                 ImVec2(center.x + r * 0.22f, center.y - r * 0.30f),
                                 color,
                                 stroke);
        break;
    }
    }
}

} // namespace arboris
