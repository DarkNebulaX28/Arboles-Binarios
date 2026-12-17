#include "Visualization/TreeCanvas.hpp"

#include <cmath>
#include <cstdio>

namespace arboris {

namespace {

constexpr float kBaseNodeRadius = 24.0f;
constexpr float kBaseTransitionSeconds = 0.32f;

float easeOutCubic(float t) noexcept {
    if (t <= 0.0f) {
        return 0.0f;
    }
    if (t >= 1.0f) {
        return 1.0f;
    }
    const float inv = 1.0f - t;
    return 1.0f - (inv * inv * inv);
}

void drawDashedCircle(ImDrawList* drawList,
                      const ImVec2& center,
                      float radius,
                      ImU32 color,
                      float thickness) {
    constexpr int kSegments = 12;
    constexpr float kTwoPi = 6.2831853f;
    for (int i = 0; i < kSegments; i += 2) {
        const float a0 = (static_cast<float>(i) / static_cast<float>(kSegments)) * kTwoPi;
        const float a1 =
            (static_cast<float>(i + 1) / static_cast<float>(kSegments)) * kTwoPi;
        drawList->PathClear();
        drawList->PathArcTo(center, radius, a0, a1, 6);
        drawList->PathStroke(color, 0, thickness);
    }
}

} // namespace

void TreeCanvas::syncLayout(const BinaryNode* root, float speedMultiplier) {
    const DynamicArray<FlatLayoutNode> newNodes = layoutEngine_.computeFlatLayout(root);
    DynamicArray<AnimatedNodePos> nextAnimated;
    nextAnimated.reserve(newNodes.size());

    for (std::size_t i = 0; i < newNodes.size(); ++i) {
        const FlatLayoutNode& node = newNodes[i];
        AnimatedNodePos anim;
        anim.key = node.key;
        anim.targetX = node.x;
        anim.targetY = node.y;

        float prevX = node.x;
        float prevY = node.y;
        if (findAnimatedPos(node.key, prevX, prevY)) {
            anim.startX = prevX;
            anim.startY = prevY;
            anim.currentX = prevX;
            anim.currentY = prevY;
        } else {
            anim.startX = node.hasParent ? node.parentX : node.x;
            anim.startY = node.hasParent ? node.parentY : node.y;
            anim.currentX = anim.startX;
            anim.currentY = anim.startY;
        }
        nextAnimated.pushBack(anim);
    }

    targetNodes_ = newNodes;
    animatedPositions_ = nextAnimated;

    const float safeSpeed = (speedMultiplier < 0.25f) ? 0.25f : speedMultiplier;
    transitionDuration_ = kBaseTransitionSeconds / safeSpeed;
    transitionElapsed_ = 0.0f;

    if (hasSelectedKey_) {
        bool stillPresent = false;
        for (std::size_t i = 0; i < targetNodes_.size(); ++i) {
            if (targetNodes_[i].key == selectedKey_) {
                stillPresent = true;
                break;
            }
        }
        if (!stillPresent) {
            hasSelectedKey_ = false;
        }
    }
}

void TreeCanvas::updateAnimation(float deltaSeconds) {
    if (transitionElapsed_ >= transitionDuration_) {
        return;
    }

    transitionElapsed_ += deltaSeconds;
    const float rawT =
        (transitionDuration_ > 0.0f) ? (transitionElapsed_ / transitionDuration_) : 1.0f;
    const float eased = easeOutCubic(rawT);

    for (std::size_t i = 0; i < animatedPositions_.size(); ++i) {
        AnimatedNodePos& pos = animatedPositions_[i];
        pos.currentX = pos.startX + (pos.targetX - pos.startX) * eased;
        pos.currentY = pos.startY + (pos.targetY - pos.startY) * eased;
    }
}

void TreeCanvas::centerView(const ImVec2& canvasSize) {
    if (targetNodes_.isEmpty()) {
        panX_ = canvasSize.x * 0.5f;
        panY_ = 80.0f;
        zoom_ = 1.0f;
        needsInitialCenter_ = false;
        return;
    }

    float minX = targetNodes_[0].x;
    float maxX = targetNodes_[0].x;
    float minY = targetNodes_[0].y;
    float maxY = targetNodes_[0].y;
    for (std::size_t i = 1; i < targetNodes_.size(); ++i) {
        if (targetNodes_[i].x < minX) {
            minX = targetNodes_[i].x;
        }
        if (targetNodes_[i].x > maxX) {
            maxX = targetNodes_[i].x;
        }
        if (targetNodes_[i].y < minY) {
            minY = targetNodes_[i].y;
        }
        if (targetNodes_[i].y > maxY) {
            maxY = targetNodes_[i].y;
        }
    }

    const float treeWidth = (maxX - minX) + 140.0f;
    const float treeHeight = (maxY - minY) + 160.0f;
    const float fitX = (canvasSize.x > 60.0f) ? (canvasSize.x * 0.88f / treeWidth) : 1.0f;
    const float fitY = (canvasSize.y > 60.0f) ? (canvasSize.y * 0.78f / treeHeight) : 1.0f;
    float fitZoom = (fitX < fitY) ? fitX : fitY;
    if (fitZoom > 1.15f) {
        fitZoom = 1.15f;
    }
    if (fitZoom < 0.35f) {
        fitZoom = 0.35f;
    }

    zoom_ = fitZoom;
    const float centerWorldX = (minX + maxX) * 0.5f;
    const float centerWorldY = (minY + maxY) * 0.5f;
    panX_ = (canvasSize.x * 0.5f) - centerWorldX * zoom_;
    panY_ = (canvasSize.y * 0.48f) - centerWorldY * zoom_;
    needsInitialCenter_ = false;
}

void TreeCanvas::render(const BinarySearchTree& tree,
                        const AnimationController& animation,
                        const ThemeColors& colors,
                        const ImVec2& canvasPos,
                        const ImVec2& canvasSize) {
    if (needsInitialCenter_ && canvasSize.x > 1.0f && canvasSize.y > 1.0f) {
        centerView(canvasSize);
    }

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 canvasMax(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y);

    drawList->AddRectFilled(canvasPos, canvasMax, colors.canvasBg);
    drawList->PushClipRect(canvasPos, canvasMax, true);
    drawGrid(drawList, canvasPos, canvasSize, colors.canvasGrid);

    ImGui::SetCursorScreenPos(canvasPos);
    ImGui::InvisibleButton("##ArborisCanvasArea",
                           canvasSize,
                           ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
    const bool isHovered = ImGui::IsItemHovered();
    const ImGuiIO& io = ImGui::GetIO();

    if (isHovered && io.MouseWheel != 0.0f) {
        const float oldZoom = zoom_;
        const float factor = (io.MouseWheel > 0.0f) ? 1.12f : 0.89f;
        zoom_ *= factor;
        if (zoom_ < 0.25f) {
            zoom_ = 0.25f;
        } else if (zoom_ > 3.0f) {
            zoom_ = 3.0f;
        }
        const float mouseLocalX = io.MousePos.x - canvasPos.x;
        const float mouseLocalY = io.MousePos.y - canvasPos.y;
        const float worldX = (mouseLocalX - panX_) / oldZoom;
        const float worldY = (mouseLocalY - panY_) / oldZoom;
        panX_ = mouseLocalX - worldX * zoom_;
        panY_ = mouseLocalY - worldY * zoom_;
    }

    if (isHovered && (ImGui::IsMouseDragging(ImGuiMouseButton_Left, 3.0f) ||
                      ImGui::IsMouseDragging(ImGuiMouseButton_Right, 1.0f))) {
        panX_ += io.MouseDelta.x;
        panY_ += io.MouseDelta.y;
    }

    const AnimationStep* activeStep = animation.currentStep();
    const float radius = kBaseNodeRadius * zoom_;
    const float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(ImGui::GetTime()) * 6.0f);

    auto toScreen = [&](float worldX, float worldY) -> ImVec2 {
        return ImVec2(canvasPos.x + panX_ + worldX * zoom_,
                      canvasPos.y + panY_ + worldY * zoom_);
    };

    // 1. Dibujar aristas
    for (std::size_t i = 0; i < targetNodes_.size(); ++i) {
        const FlatLayoutNode& node = targetNodes_[i];
        if (!node.hasParent) {
            continue;
        }

        float childX = node.x;
        float childY = node.y;
        findAnimatedPos(node.key, childX, childY);

        float parentX = node.parentX;
        float parentY = node.parentY;
        findAnimatedPos(node.parentKey, parentX, parentY);

        const ImVec2 pScreen = toScreen(parentX, parentY);
        const ImVec2 cScreen = toScreen(childX, childY);

        ImU32 edgeColor = colors.edgeNormal;
        float edgeWidth = 2.0f * (zoom_ > 0.7f ? zoom_ : 0.7f);
        if (activeStep != nullptr &&
            (activeStep->primaryKey == node.key || activeStep->primaryKey == node.parentKey) &&
            (activeStep->kind == StepKind::CompareKey || activeStep->kind == StepKind::VisitNode)) {
            edgeColor = colors.stateComparing;
            edgeWidth = 3.5f;
        }

        drawList->AddLine(pScreen, cScreen, edgeColor, edgeWidth);
    }

    // 2. Dibujar nodos y gestionar clic de seleccion
    const bool clickedCanvas =
        isHovered && ImGui::IsMouseReleased(ImGuiMouseButton_Left) &&
        !ImGui::IsMouseDragging(ImGuiMouseButton_Left, 3.0f);

    for (std::size_t i = 0; i < targetNodes_.size(); ++i) {
        const FlatLayoutNode& node = targetNodes_[i];
        float worldX = node.x;
        float worldY = node.y;
        findAnimatedPos(node.key, worldX, worldY);
        const ImVec2 center = toScreen(worldX, worldY);

        if (clickedCanvas) {
            const float dx = io.MousePos.x - center.x;
            const float dy = io.MousePos.y - center.y;
            if ((dx * dx + dy * dy) <= (radius * radius)) {
                hasSelectedKey_ = true;
                selectedKey_ = node.key;
            }
        }

        ImU32 fillColor = colors.nodeFill;
        ImU32 borderColor = colors.nodeBorder;
        float borderThickness = 2.5f;
        bool doubleRing = false;
        bool dashedRing = false;
        bool pulseRing = false;

        const bool imbalancedInBst =
            (tree.mode() == TreeMode::StandardBST) &&
            (node.balanceFactorValue < -1 || node.balanceFactorValue > 1);
        if (imbalancedInBst) {
            borderColor = colors.stateImbalanced;
            doubleRing = true;
        }

        if (animation.isKeyVisited(node.key)) {
            borderColor = colors.stateVisited;
            borderThickness = 3.0f;
        }

        if (animation.isKeyInFrontier(node.key)) {
            borderColor = colors.stateFrontier;
            dashedRing = true;
        }

        if (activeStep != nullptr &&
            (activeStep->primaryKey == node.key || activeStep->secondaryKey == node.key)) {
            switch (activeStep->kind) {
            case StepKind::CompareKey:
            case StepKind::VisitNode:
                borderColor = colors.stateComparing;
                pulseRing = true;
                break;
            case StepKind::InsertNode:
            case StepKind::HighlightFound:
            case StepKind::BalanceTree:
                borderColor = colors.stateFound;
                doubleRing = true;
                break;
            case StepKind::MarkForRemoval:
                borderColor = colors.stateRemoval;
                dashedRing = true;
                borderThickness = 3.5f;
                break;
            case StepKind::RotateLL:
            case StepKind::RotateRR:
            case StepKind::RotateLR:
            case StepKind::RotateRL:
                borderColor = colors.statePivot;
                doubleRing = true;
                break;
            case StepKind::ReportImbalance:
                borderColor = colors.stateImbalanced;
                doubleRing = true;
                break;
            case StepKind::EnqueueBFS:
            case StepKind::PushDFS:
                borderColor = colors.stateFrontier;
                dashedRing = true;
                break;
            }
        }

        if (hasSelectedKey_ && selectedKey_ == node.key) {
            drawList->AddCircle(center, radius + 6.5f, colors.accentPrimary, 32, 2.0f);
        }

        drawList->AddCircleFilled(center, radius, fillColor, 32);
        if (dashedRing) {
            drawDashedCircle(drawList, center, radius, borderColor, borderThickness);
        } else {
            drawList->AddCircle(center, radius, borderColor, 32, borderThickness);
        }

        if (doubleRing) {
            drawList->AddCircle(center, radius + 4.0f, borderColor, 32, 1.8f);
        }
        if (pulseRing) {
            drawList->AddCircle(
                center, radius + 3.0f + pulse * 4.5f, borderColor, 32, 1.8f);
        }

        char keyText[32];
        std::snprintf(keyText, sizeof(keyText), "%d", node.key);
        const ImVec2 keySize = ImGui::CalcTextSize(keyText);
        drawList->AddText(
            ImVec2(center.x - keySize.x * 0.5f, center.y - keySize.y * 0.5f),
            colors.textPrimary,
            keyText);

        if (zoom_ >= 0.55f) {
            char metaText[48];
            std::snprintf(metaText,
                          sizeof(metaText),
                          "h:%d | FE:%d",
                          node.height,
                          node.balanceFactorValue);
            const ImVec2 metaSize = ImGui::CalcTextSize(metaText);
            drawList->AddText(
                ImVec2(center.x - metaSize.x * 0.5f, center.y + radius + 4.0f),
                imbalancedInBst ? colors.stateImbalanced : colors.textSecondary,
                metaText);
        }
    }

    if (targetNodes_.isEmpty()) {
        const char* emptyMsg = "Árbol vacío. Inserta valores o carga un preset desde el panel.";
        const ImVec2 msgSize = ImGui::CalcTextSize(emptyMsg);
        drawList->AddText(ImVec2(canvasPos.x + (canvasSize.x - msgSize.x) * 0.5f,
                                 canvasPos.y + (canvasSize.y - msgSize.y) * 0.5f),
                          colors.textSecondary,
                          emptyMsg);
    }

    drawList->PopClipRect();
}

bool TreeCanvas::hasSelectedKey() const noexcept {
    return hasSelectedKey_;
}

int TreeCanvas::selectedKey() const noexcept {
    return selectedKey_;
}

void TreeCanvas::clearSelection() noexcept {
    hasSelectedKey_ = false;
}

bool TreeCanvas::findAnimatedPos(int key, float& outX, float& outY) const noexcept {
    for (std::size_t i = 0; i < animatedPositions_.size(); ++i) {
        if (animatedPositions_[i].key == key) {
            outX = animatedPositions_[i].currentX;
            outY = animatedPositions_[i].currentY;
            return true;
        }
    }
    return false;
}

void TreeCanvas::drawGrid(ImDrawList* drawList,
                          const ImVec2& origin,
                          const ImVec2& size,
                          ImU32 gridColor) const {
    const float step = 36.0f * zoom_;
    if (step < 12.0f) {
        return;
    }

    float offsetX = std::fmod(panX_, step);
    if (offsetX < 0.0f) {
        offsetX += step;
    }
    float offsetY = std::fmod(panY_, step);
    if (offsetY < 0.0f) {
        offsetY += step;
    }

    for (float x = origin.x + offsetX; x < origin.x + size.x; x += step) {
        drawList->AddLine(ImVec2(x, origin.y), ImVec2(x, origin.y + size.y), gridColor, 1.0f);
    }
    for (float y = origin.y + offsetY; y < origin.y + size.y; y += step) {
        drawList->AddLine(ImVec2(origin.x, y), ImVec2(origin.x + size.x, y), gridColor, 1.0f);
    }
}

} // namespace arboris
