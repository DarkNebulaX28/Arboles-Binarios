#include "Visualization/TreeCanvas.hpp"

#include <cmath>
#include <cstdio>
#include <utility>

namespace arboris {

namespace {

constexpr float kBaseNodeRadius = 23.0f;
constexpr float kBaseTransitionSeconds = 0.32f;

float clamp01(float t) noexcept {
    if (t <= 0.0f) {
        return 0.0f;
    }
    if (t >= 1.0f) {
        return 1.0f;
    }
    return t;
}

float easeOutCubic(float t) noexcept {
    const float c = clamp01(t);
    const float inv = 1.0f - c;
    return 1.0f - (inv * inv * inv);
}

float easeOutBack(float t) noexcept {
    const float c = clamp01(t);
    constexpr float c1 = 1.70158f;
    constexpr float c3 = c1 + 1.0f;
    const float u = c - 1.0f;
    return 1.0f + c3 * u * u * u + c1 * u * u;
}

ImU32 withAlpha(ImU32 color, int alpha) noexcept {
    const int clamped = (alpha < 0) ? 0 : (alpha > 255 ? 255 : alpha);
    return (color & 0x00FFFFFFU) | (static_cast<ImU32>(clamped) << 24U);
}

ImVec2 evalBezierCubic(const ImVec2& p0,
                       const ImVec2& p1,
                       const ImVec2& p2,
                       const ImVec2& p3,
                       float t) noexcept {
    const float u = 1.0f - t;
    const float tt = t * t;
    const float uu = u * u;
    const float uuu = uu * u;
    const float ttt = tt * t;
    return ImVec2(uuu * p0.x + 3.0f * uu * t * p1.x + 3.0f * u * tt * p2.x + ttt * p3.x,
                  uuu * p0.y + 3.0f * uu * t * p1.y + 3.0f * u * tt * p2.y + ttt * p3.y);
}

void drawDashedCircle(ImDrawList* drawList,
                      const ImVec2& center,
                      float radius,
                      ImU32 color,
                      float thickness) {
    constexpr int kSegments = 14;
    constexpr float kTwoPi = 6.2831853f;
    for (int i = 0; i < kSegments; i += 2) {
        const float a0 = (static_cast<float>(i) / static_cast<float>(kSegments)) * kTwoPi;
        const float a1 = (static_cast<float>(i + 1) / static_cast<float>(kSegments)) * kTwoPi;
        drawList->PathClear();
        drawList->PathArcTo(center, radius, a0, a1, 6);
        drawList->PathStroke(color, 0, thickness);
    }
}

void drawAmbientGlow(ImDrawList* drawList, const ImVec2& center, float radius, ImU32 color) {
    drawList->AddCircleFilled(center, radius + 12.0f, withAlpha(color, 16), 32);
    drawList->AddCircleFilled(center, radius + 7.0f, withAlpha(color, 32), 32);
    drawList->AddCircleFilled(center, radius + 3.0f, withAlpha(color, 52), 32);
}

void drawRotationArc(ImDrawList* drawList,
                     const ImVec2& center,
                     float radius,
                     ImU32 color,
                     bool clockwise,
                     float timeSec) {
    const float spin = std::fmod(timeSec * (clockwise ? 1.4f : -1.4f), 6.2831853f);
    const float startAngle = (clockwise ? -2.35f : -0.75f) + spin;
    const float endAngle = (clockwise ? -0.75f : -2.35f) + spin;
    drawList->PathClear();
    drawList->PathArcTo(center, radius, startAngle, endAngle, 14);
    drawList->PathStroke(color, 0, 2.2f);

    const float tipX = center.x + std::cos(endAngle) * radius;
    const float tipY = center.y + std::sin(endAngle) * radius;
    drawList->AddCircleFilled(ImVec2(tipX, tipY), 3.4f, color);
}

const char* rotationBadgeText(StepKind kind) noexcept {
    switch (kind) {
    case StepKind::RotateLL:
        return "LL";
    case StepKind::RotateRR:
        return "RR";
    case StepKind::RotateLR:
        return "LR";
    case StepKind::RotateRL:
        return "RL";
    default:
        return nullptr;
    }
}

bool arrayContainsKey(const DynamicArray<int>& arr, int key) noexcept {
    for (std::size_t i = 0; i < arr.size(); ++i) {
        if (arr[i] == key) {
            return true;
        }
    }
    return false;
}

} // namespace

void TreeCanvas::syncLayout(const BinaryNode* root, float speedMultiplier) {
    DynamicArray<FlatLayoutNode> newNodes = layoutEngine_.computeFlatLayout(root);
    DynamicArray<AnimatedNodePos> nextAnimated;
    nextAnimated.reserve(newNodes.size());

    for (std::size_t i = 0; i < newNodes.size(); ++i) {
        const FlatLayoutNode& node = newNodes[i];
        AnimatedNodePos anim;
        anim.key = node.key;
        anim.targetX = node.x;
        anim.targetY = node.y;

        if (node.hasParent) {
            for (std::size_t p = 0; p < newNodes.size(); ++p) {
                if (newNodes[p].key == node.parentKey) {
                    anim.parentIndex = static_cast<int>(p);
                    break;
                }
            }
        }

        float prevX = node.x;
        float prevY = node.y;
        float prevSpawn = 1.0f;
        float prevHover = 0.0f;
        if (findAnimatedPos(node.key, prevX, prevY, prevSpawn, prevHover)) {
            anim.startX = prevX;
            anim.startY = prevY;
            anim.currentX = prevX;
            anim.currentY = prevY;
            anim.spawnT = prevSpawn;
            anim.hoverT = prevHover;
        } else {
            anim.startX = node.hasParent ? node.parentX : node.x;
            anim.startY = node.hasParent ? node.parentY : node.y;
            anim.currentX = anim.startX;
            anim.currentY = anim.startY;
            anim.spawnT = 0.0f;
            anim.hoverT = 0.0f;
        }
        nextAnimated.pushBack(anim);
    }

    targetNodes_ = std::move(newNodes);
    animatedPositions_ = std::move(nextAnimated);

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

void TreeCanvas::triggerRipple(int key, ImU32 color, float duration) {
    NodeRipple ripple;
    ripple.key = key;
    ripple.age = 0.0f;
    ripple.duration = duration;
    ripple.color = color;
    ripples_.pushBack(ripple);
}

void TreeCanvas::updateAnimation(float deltaSeconds) {
    const float dt = (deltaSeconds > 0.05f) ? 0.05f : (deltaSeconds < 0.0f ? 0.0f : deltaSeconds);

    // Camara exponencial suave con snap a epsilon en reposo
    const float camAlpha = 1.0f - std::exp(-12.0f * dt);
    panX_ += (targetPanX_ - panX_) * camAlpha;
    panY_ += (targetPanY_ - panY_) * camAlpha;
    zoom_ += (targetZoom_ - zoom_) * camAlpha;
    if (std::fabs(targetPanX_ - panX_) <= 0.25f) {
        panX_ = targetPanX_;
    }
    if (std::fabs(targetPanY_ - panY_) <= 0.25f) {
        panY_ = targetPanY_;
    }
    if (std::fabs(targetZoom_ - zoom_) <= 0.0015f) {
        zoom_ = targetZoom_;
    }

    // Posiciones de nodos + pop-in spring
    if (transitionElapsed_ < transitionDuration_) {
        transitionElapsed_ += dt;
    }
    const float rawT =
        (transitionDuration_ > 0.0f) ? (transitionElapsed_ / transitionDuration_) : 1.0f;
    const float eased = easeOutCubic(rawT);

    for (std::size_t i = 0; i < animatedPositions_.size(); ++i) {
        AnimatedNodePos& pos = animatedPositions_[i];
        pos.currentX = pos.startX + (pos.targetX - pos.startX) * eased;
        pos.currentY = pos.startY + (pos.targetY - pos.startY) * eased;
        if (pos.spawnT < 1.0f) {
            pos.spawnT = clamp01(pos.spawnT + dt * 3.4f);
        }
    }

    // Ondas ripple activas
    for (std::size_t i = 0; i < ripples_.size();) {
        ripples_[i].age += dt;
        if (ripples_[i].age >= ripples_[i].duration) {
            ripples_[i] = ripples_[ripples_.size() - 1];
            ripples_.popBack();
        } else {
            ++i;
        }
    }
}

bool TreeCanvas::isAnimating() const noexcept {
    if (std::fabs(targetPanX_ - panX_) > 0.25f || std::fabs(targetPanY_ - panY_) > 0.25f ||
        std::fabs(targetZoom_ - zoom_) > 0.0015f || transitionElapsed_ < transitionDuration_ ||
        !ripples_.isEmpty()) {
        return true;
    }
    for (std::size_t i = 0; i < animatedPositions_.size(); ++i) {
        const AnimatedNodePos& pos = animatedPositions_[i];
        if (pos.spawnT < 0.999f || (pos.hoverT > 0.001f && pos.hoverT < 0.999f)) {
            return true;
        }
    }
    return false;
}

void TreeCanvas::centerView(const ImVec2& canvasSize) {
    if (targetNodes_.isEmpty()) {
        targetPanX_ = canvasSize.x * 0.5f;
        targetPanY_ = 96.0f;
        targetZoom_ = 1.0f;
        if (needsInitialCenter_) {
            panX_ = targetPanX_;
            panY_ = targetPanY_;
            zoom_ = targetZoom_;
        }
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

    const float treeWidth = (maxX - minX) + 170.0f;
    const float treeHeight = (maxY - minY) + 190.0f;
    const float fitX = (canvasSize.x > 80.0f) ? (canvasSize.x * 0.82f / treeWidth) : 1.0f;
    const float fitY = (canvasSize.y > 80.0f) ? (canvasSize.y * 0.70f / treeHeight) : 1.0f;
    float fitZoom = (fitX < fitY) ? fitX : fitY;
    if (fitZoom > 1.15f) {
        fitZoom = 1.15f;
    }
    if (fitZoom < 0.35f) {
        fitZoom = 0.35f;
    }

    targetZoom_ = fitZoom;
    const float centerWorldX = (minX + maxX) * 0.5f;
    const float centerWorldY = (minY + maxY) * 0.5f;
    targetPanX_ = (canvasSize.x * 0.5f) - centerWorldX * targetZoom_;
    targetPanY_ = (canvasSize.y * 0.48f) - centerWorldY * targetZoom_;

    if (needsInitialCenter_) {
        panX_ = targetPanX_;
        panY_ = targetPanY_;
        zoom_ = targetZoom_;
    }
    needsInitialCenter_ = false;
}

void TreeCanvas::zoomIn(const ImVec2& canvasSize) {
    zoomAroundCenter(1.16f, canvasSize);
}

void TreeCanvas::zoomOut(const ImVec2& canvasSize) {
    zoomAroundCenter(0.86f, canvasSize);
}

int TreeCanvas::zoomPercent() const noexcept {
    return static_cast<int>(std::round(targetZoom_ * 100.0f));
}

void TreeCanvas::render(const BinarySearchTree& tree,
                        const AnimationController& animation,
                        const ThemeColors& colors,
                        const FontSet& fonts,
                        const ImVec2& canvasPos,
                        const ImVec2& canvasSize,
                        const char* canvasId) {
    if (needsInitialCenter_ && canvasSize.x > 1.0f && canvasSize.y > 1.0f) {
        centerView(canvasSize);
    }

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    const ImVec2 canvasMax(canvasPos.x + canvasSize.x, canvasPos.y + canvasSize.y);

    drawList->AddRectFilled(canvasPos, canvasMax, colors.canvasBg);
    drawList->PushClipRect(canvasPos, canvasMax, true);
    drawDotGrid(drawList, canvasPos, canvasSize, colors.dotGridColor);

    ImGui::SetCursorScreenPos(canvasPos);
    ImGui::InvisibleButton(canvasId,
                           canvasSize,
                           ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
    const bool isHovered = ImGui::IsItemHovered();
    const ImGuiIO& io = ImGui::GetIO();

    if (isHovered && io.MouseWheel != 0.0f) {
        const float oldZoom = targetZoom_;
        const float factor = (io.MouseWheel > 0.0f) ? 1.14f : 0.88f;
        targetZoom_ *= factor;
        if (targetZoom_ < 0.25f) {
            targetZoom_ = 0.25f;
        } else if (targetZoom_ > 3.0f) {
            targetZoom_ = 3.0f;
        }
        const float mouseLocalX = io.MousePos.x - canvasPos.x;
        const float mouseLocalY = io.MousePos.y - canvasPos.y;
        const float worldX = (mouseLocalX - targetPanX_) / oldZoom;
        const float worldY = (mouseLocalY - targetPanY_) / oldZoom;
        targetPanX_ = mouseLocalX - worldX * targetZoom_;
        targetPanY_ = mouseLocalY - worldY * targetZoom_;
    }

    if (isHovered && (ImGui::IsMouseDragging(ImGuiMouseButton_Left, 3.0f) ||
                      ImGui::IsMouseDragging(ImGuiMouseButton_Right, 1.0f))) {
        panX_ += io.MouseDelta.x;
        panY_ += io.MouseDelta.y;
        targetPanX_ = panX_;
        targetPanY_ = panY_;
    }

    const AnimationStep* activeStep = animation.currentStep();
    const std::size_t currentStepIdx = animation.currentStepIndex();
    if (activeStep != nullptr &&
        (activeStep != lastStepPtr_ || currentStepIdx != lastStepTracked_)) {
        lastStepPtr_ = activeStep;
        lastStepTracked_ = currentStepIdx;
        if (activeStep->kind == StepKind::InsertNode ||
            activeStep->kind == StepKind::HighlightFound ||
            activeStep->kind == StepKind::BalanceTree) {
            triggerRipple(activeStep->primaryKey, colors.stateFound);
        } else if (activeStep->kind == StepKind::RotateLL ||
                   activeStep->kind == StepKind::RotateRR ||
                   activeStep->kind == StepKind::RotateLR ||
                   activeStep->kind == StepKind::RotateRL) {
            triggerRipple(activeStep->primaryKey, colors.statePivot, 0.72f);
        }
    } else if (activeStep == nullptr) {
        lastStepPtr_ = nullptr;
        lastStepTracked_ = static_cast<std::size_t>(-1);
    }

    const float timeSec = static_cast<float>(ImGui::GetTime());
    const float baseRadius = kBaseNodeRadius * zoom_;
    const float pulse = 0.5f + 0.5f * std::sin(timeSec * 5.2f);
    const float dt = (io.DeltaTime > 0.05f) ? 0.05f : io.DeltaTime;

    auto toScreen = [&](float worldX, float worldY) -> ImVec2 {
        return ImVec2(canvasPos.x + panX_ + worldX * zoom_,
                      canvasPos.y + panY_ + worldY * zoom_);
    };

    const float cullMargin = baseRadius + 56.0f;
    const float cullMinX = canvasPos.x - cullMargin;
    const float cullMaxX = canvasMax.x + cullMargin;
    const float cullMinY = canvasPos.y - cullMargin;
    const float cullMaxY = canvasMax.y + cullMargin;
    const bool hasAnimPositions = (animatedPositions_.size() == targetNodes_.size());

    // 1. Aristas con curvas Bezier cubicas + particula luminosa viajera en arista activa
    for (std::size_t i = 0; i < targetNodes_.size(); ++i) {
        const FlatLayoutNode& node = targetNodes_[i];
        if (!node.hasParent) {
            continue;
        }

        const float childX = hasAnimPositions ? animatedPositions_[i].currentX : node.x;
        const float childY = hasAnimPositions ? animatedPositions_[i].currentY : node.y;

        float parentX = node.parentX;
        float parentY = node.parentY;
        if (hasAnimPositions) {
            const int parentIdx = animatedPositions_[i].parentIndex;
            if (parentIdx >= 0 && static_cast<std::size_t>(parentIdx) < animatedPositions_.size()) {
                parentX = animatedPositions_[static_cast<std::size_t>(parentIdx)].currentX;
                parentY = animatedPositions_[static_cast<std::size_t>(parentIdx)].currentY;
            }
        }

        const ImVec2 pScreen = toScreen(parentX, parentY);
        const ImVec2 cScreen = toScreen(childX, childY);
        if ((pScreen.x < cullMinX && cScreen.x < cullMinX) ||
            (pScreen.x > cullMaxX && cScreen.x > cullMaxX) ||
            (pScreen.y < cullMinY && cScreen.y < cullMinY) ||
            (pScreen.y > cullMaxY && cScreen.y > cullMaxY)) {
            continue;
        }
        const float dy = (cScreen.y - pScreen.y) * 0.52f;
        const ImVec2 cp1(pScreen.x, pScreen.y + dy);
        const ImVec2 cp2(cScreen.x, cScreen.y - dy);

        const bool edgeOnPath =
            !highlightedPath_.isEmpty() && arrayContainsKey(highlightedPath_, node.key) &&
            arrayContainsKey(highlightedPath_, node.parentKey);
        const bool edgeActive =
            activeStep != nullptr && activeStep->primaryKey == node.key &&
            (activeStep->kind == StepKind::CompareKey || activeStep->kind == StepKind::VisitNode ||
             activeStep->kind == StepKind::HighlightFound);

        if (edgeActive) {
            const ImU32 glowCol = (activeStep->kind == StepKind::HighlightFound)
                                      ? colors.stateFound
                                      : colors.stateComparing;
            drawList->AddBezierCubic(pScreen, cp1, cp2, cScreen, withAlpha(glowCol, 65), 6.5f);
            drawList->AddBezierCubic(pScreen, cp1, cp2, cScreen, glowCol, 2.6f);

            const float flowT = std::fmod(timeSec * 1.75f, 1.0f);
            const ImVec2 spark = evalBezierCubic(pScreen, cp1, cp2, cScreen, flowT);
            drawList->AddCircleFilled(spark, 6.0f, withAlpha(glowCol, 70));
            drawList->AddCircleFilled(spark, 3.0f, glowCol);
        } else if (edgeOnPath) {
            drawList->AddBezierCubic(pScreen, cp1, cp2, cScreen, withAlpha(colors.stateFrontier, 70), 6.0f);
            drawList->AddBezierCubic(pScreen, cp1, cp2, cScreen, colors.stateFrontier, 2.8f);
        } else {
            const float edgeWidth = 1.6f * (zoom_ > 0.7f ? zoom_ : 0.7f);
            drawList->AddBezierCubic(pScreen, cp1, cp2, cScreen, colors.edgeNormal, edgeWidth);
        }
    }

    // 2. Ondas expansivas (ripples) detras de los nodos
    for (std::size_t i = 0; i < ripples_.size(); ++i) {
        const NodeRipple& ripple = ripples_[i];
        float rx = 0.0f;
        float ry = 0.0f;
        float spawnT = 1.0f;
        float hoverT = 0.0f;
        if (!findAnimatedPos(ripple.key, rx, ry, spawnT, hoverT)) {
            continue;
        }
        const ImVec2 center = toScreen(rx, ry);
        const float progress = clamp01(ripple.age / ripple.duration);
        const float easedR = easeOutCubic(progress);
        const float ringRadius = baseRadius + easedR * 26.0f * zoom_;
        const int ringAlpha = static_cast<int>((1.0f - progress) * 185.0f);
        drawList->AddCircle(center, ringRadius, withAlpha(ripple.color, ringAlpha), 32, 2.0f);
    }

    // 3. Nodos circulares + pildoras h | FE dibujadas despues de las aristas
    const bool clickedCanvas =
        isHovered && ImGui::IsMouseReleased(ImGuiMouseButton_Left) &&
        !ImGui::IsMouseDragging(ImGuiMouseButton_Left, 3.0f);
    const bool rightClickedCanvas =
        isHovered && ImGui::IsMouseReleased(ImGuiMouseButton_Right) &&
        !ImGui::IsMouseDragging(ImGuiMouseButton_Right, 3.0f);

    bool hasHoveredNode = false;
    FlatLayoutNode hoveredNodeInfo{};

    for (std::size_t i = 0; i < targetNodes_.size(); ++i) {
        const FlatLayoutNode& node = targetNodes_[i];
        float worldX = node.x;
        float worldY = node.y;
        float spawnT = 1.0f;
        float hoverT = 0.0f;
        if (hasAnimPositions) {
            const AnimatedNodePos& animPos = animatedPositions_[i];
            worldX = animPos.currentX;
            worldY = animPos.currentY;
            spawnT = animPos.spawnT;
            hoverT = animPos.hoverT;
        }

        const float springScale =
            (spawnT < 1.0f) ? (0.25f + 0.75f * easeOutBack(spawnT)) : 1.0f;
        const ImVec2 center = toScreen(worldX, worldY);
        const float hitRadius = baseRadius * springScale;

        const bool inViewport = (center.x >= cullMinX && center.x <= cullMaxX &&
                                 center.y >= cullMinY && center.y <= cullMaxY);
        if (!inViewport) {
            if (hasAnimPositions && animatedPositions_[i].hoverT > 0.0f) {
                animatedPositions_[i].hoverT =
                    clamp01(animatedPositions_[i].hoverT - dt * 12.0f);
            }
            continue;
        }

        const float dx = io.MousePos.x - center.x;
        const float dy = io.MousePos.y - center.y;
        const bool nodeHovered = isHovered && ((dx * dx + dy * dy) <= (hitRadius * hitRadius));
        if (hasAnimPositions) {
            const float step = dt * 12.0f;
            hoverT = clamp01(animatedPositions_[i].hoverT + (nodeHovered ? step : -step));
            animatedPositions_[i].hoverT = hoverT;
        }

        if (nodeHovered) {
            hasHoveredNode = true;
            hoveredNodeInfo = node;
            if (clickedCanvas) {
                hasSelectedKey_ = true;
                selectedKey_ = node.key;
            }
            if (rightClickedCanvas) {
                hasSelectedKey_ = true;
                selectedKey_ = node.key;
                hasRightClickedKey_ = true;
                rightClickedKey_ = node.key;
            }
        }

        const float radius = hitRadius + hoverT * 2.2f * zoom_;

        ImU32 fillColor = colors.nodeFill;
        ImU32 borderColor = colors.nodeBorder;
        ImU32 textColor = colors.textPrimary;
        float borderThickness = 1.8f;
        bool doubleRing = false;
        bool dashedRing = false;
        bool pulseRing = false;
        bool hasGlow = false;
        ImU32 glowColor = colors.accentPrimary;
        const char* rotBadge = nullptr;
        bool rotClockwise = true;

        const bool imbalancedInBst =
            (tree.mode() == TreeMode::StandardBST) &&
            (node.balanceFactorValue < -1 || node.balanceFactorValue > 1);
        if (imbalancedInBst) {
            borderColor = colors.stateImbalanced;
            doubleRing = true;
            hasGlow = true;
            glowColor = colors.stateImbalanced;
        }

        if (animation.isKeyVisited(node.key)) {
            borderColor = colors.stateVisited;
            borderThickness = 2.2f;
        }

        if (animation.isKeyInFrontier(node.key)) {
            borderColor = colors.stateFrontier;
            dashedRing = true;
        }

        if (!highlightedSubtree_.isEmpty() && arrayContainsKey(highlightedSubtree_, node.key)) {
            borderColor = colors.accentBright;
            borderThickness = 2.4f;
            hasGlow = true;
            glowColor = colors.accentPrimary;
        }

        if (!highlightedPath_.isEmpty() && arrayContainsKey(highlightedPath_, node.key)) {
            const bool isLca = hasLcaHighlight_ && (node.key == lcaHighlightKey_);
            borderColor = isLca ? colors.stateFound : colors.stateFrontier;
            doubleRing = isLca;
            hasGlow = true;
            glowColor = borderColor;
        }

        bool isPrimaryActive = false;
        if (activeStep != nullptr &&
            (activeStep->primaryKey == node.key || activeStep->secondaryKey == node.key)) {
            isPrimaryActive = (activeStep->primaryKey == node.key);
            switch (activeStep->kind) {
            case StepKind::CompareKey:
            case StepKind::VisitNode:
                borderColor = colors.stateComparing;
                textColor = colors.stateComparing;
                borderThickness = 2.2f;
                pulseRing = true;
                hasGlow = true;
                glowColor = colors.stateComparing;
                break;
            case StepKind::InsertNode:
            case StepKind::HighlightFound:
            case StepKind::BalanceTree:
                borderColor = colors.stateFound;
                textColor = colors.accentBright;
                borderThickness = 2.2f;
                doubleRing = true;
                hasGlow = true;
                glowColor = colors.stateFound;
                break;
            case StepKind::MarkForRemoval:
                borderColor = colors.stateRemoval;
                textColor = colors.stateRemoval;
                dashedRing = true;
                borderThickness = 2.6f;
                hasGlow = true;
                glowColor = colors.stateRemoval;
                break;
            case StepKind::RotateLL:
            case StepKind::RotateLR:
                borderColor = colors.statePivot;
                textColor = colors.statePivot;
                doubleRing = true;
                hasGlow = true;
                glowColor = colors.statePivot;
                if (isPrimaryActive) {
                    rotBadge = rotationBadgeText(activeStep->kind);
                    rotClockwise = true;
                }
                break;
            case StepKind::RotateRR:
            case StepKind::RotateRL:
                borderColor = colors.statePivot;
                textColor = colors.statePivot;
                doubleRing = true;
                hasGlow = true;
                glowColor = colors.statePivot;
                if (isPrimaryActive) {
                    rotBadge = rotationBadgeText(activeStep->kind);
                    rotClockwise = false;
                }
                break;
            case StepKind::ReportImbalance:
            case StepKind::NotFound:
                borderColor = colors.stateImbalanced;
                doubleRing = true;
                hasGlow = true;
                glowColor = colors.stateImbalanced;
                break;
            case StepKind::EnqueueBFS:
            case StepKind::PushDFS:
                borderColor = colors.stateFrontier;
                dashedRing = true;
                break;
            }
        }

        if (hasGlow) {
            drawAmbientGlow(drawList, center, radius, glowColor);
        } else if (hoverT > 0.02f) {
            drawList->AddCircleFilled(
                center, radius + 5.0f * hoverT, withAlpha(colors.accentPrimary, static_cast<int>(38.0f * hoverT)), 32);
        }

        if (hasSelectedKey_ && selectedKey_ == node.key) {
            drawList->AddCircle(center, radius + 5.5f, colors.accentPrimary, 32, 1.8f);
        }

        drawList->AddCircleFilled(center, radius, fillColor, 32);
        if (dashedRing) {
            drawDashedCircle(drawList, center, radius, borderColor, borderThickness);
        } else {
            const ImU32 finalBorder =
                (hoverT > 0.1f && !hasGlow) ? colors.accentPrimary : borderColor;
            drawList->AddCircle(center, radius, finalBorder, 32, borderThickness);
        }

        if (doubleRing) {
            drawList->AddCircle(center, radius + 3.8f, borderColor, 32, 1.4f);
        }
        if (pulseRing) {
            drawList->AddCircle(
                center, radius + 2.5f + pulse * 4.5f, withAlpha(borderColor, 145), 32, 1.4f);
        }
        if (rotBadge != nullptr) {
            drawRotationArc(drawList, center, radius + 9.0f, borderColor, rotClockwise, timeSec);
            if (fonts.monoSmall != nullptr) {
                ImGui::PushFont(fonts.monoSmall);
            }
            const ImVec2 bSize = ImGui::CalcTextSize(rotBadge);
            const ImVec2 bPos(center.x + radius + 6.0f, center.y - radius - 4.0f);
            drawList->AddRectFilled(bPos,
                                    ImVec2(bPos.x + bSize.x + 10.0f, bPos.y + bSize.y + 4.0f),
                                    colors.surfaceElevated,
                                    5.0f);
            drawList->AddRect(bPos,
                              ImVec2(bPos.x + bSize.x + 10.0f, bPos.y + bSize.y + 4.0f),
                              colors.statePivot,
                              5.0f,
                              0,
                              1.0f);
            drawList->AddText(ImVec2(bPos.x + 5.0f, bPos.y + 2.0f), colors.statePivot, rotBadge);
            if (fonts.monoSmall != nullptr) {
                ImGui::PopFont();
            }
        }

        // Clave centrada en fuente monoespaciada bold
        if (fonts.monoBold != nullptr) {
            ImGui::PushFont(fonts.monoBold);
        }
        char keyText[32];
        std::snprintf(keyText, sizeof(keyText), "%d", node.key);
        const ImVec2 keySize = ImGui::CalcTextSize(keyText);
        drawList->AddText(ImVec2(center.x - keySize.x * 0.5f, center.y - keySize.y * 0.5f),
                          textColor,
                          keyText);
        if (fonts.monoBold != nullptr) {
            ImGui::PopFont();
        }

        // Pildora compacta h · FE debajo del nodo (por encima de las aristas)
        if (zoom_ >= 0.58f && spawnT > 0.65f) {
            if (fonts.monoSmall != nullptr) {
                ImGui::PushFont(fonts.monoSmall);
            }
            char metaText[48];
            std::snprintf(metaText,
                          sizeof(metaText),
                          "h:%d · FE:%d",
                          node.height,
                          node.balanceFactorValue);
            const ImVec2 metaSize = ImGui::CalcTextSize(metaText);
            const float pillW = metaSize.x + 12.0f;
            const float pillH = metaSize.y + 5.0f;
            const ImVec2 pillMin(center.x - pillW * 0.5f, center.y + radius + 5.0f);
            const ImVec2 pillMax(pillMin.x + pillW, pillMin.y + pillH);

            const ImU32 pillBg = isPrimaryActive && activeStep->kind == StepKind::CompareKey
                                     ? withAlpha(colors.stateComparing, 28)
                                     : colors.surfaceCard;
            const ImU32 pillBorder =
                imbalancedInBst
                    ? colors.stateImbalanced
                    : (isPrimaryActive && activeStep->kind == StepKind::CompareKey
                           ? withAlpha(colors.stateComparing, 125)
                           : colors.borderSubtle);
            const ImU32 pillText =
                imbalancedInBst
                    ? colors.stateImbalanced
                    : (isPrimaryActive && activeStep->kind == StepKind::CompareKey
                           ? colors.stateComparing
                           : colors.textSecondary);

            drawList->AddRectFilled(pillMin, pillMax, pillBg, 5.0f);
            drawList->AddRect(pillMin, pillMax, pillBorder, 5.0f, 0, 1.0f);
            drawList->AddText(ImVec2(pillMin.x + 6.0f, pillMin.y + 2.5f), pillText, metaText);
            if (fonts.monoSmall != nullptr) {
                ImGui::PopFont();
            }
        }
    }

    // Doble clic en el fondo vacio para centrar suavemente
    if (isHovered && !hasHoveredNode && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        centerView(canvasSize);
    }

    if (hasHoveredNode) {
        ImGui::SetTooltip("Nodo %d  ·  Altura: %d  ·  FE: %d\nClic para inspeccionar",
                          hoveredNodeInfo.key,
                          hoveredNodeInfo.height,
                          hoveredNodeInfo.balanceFactorValue);
    }

    drawList->PopClipRect();
}

void TreeCanvas::setHighlightedPath(const DynamicArray<int>& pathKeys,
                                    int lcaKey,
                                    bool hasLca) {
    highlightedPath_ = pathKeys;
    lcaHighlightKey_ = lcaKey;
    hasLcaHighlight_ = hasLca;
}

void TreeCanvas::setHighlightedSubtree(const DynamicArray<int>& subtreeKeys) {
    highlightedSubtree_ = subtreeKeys;
}

void TreeCanvas::clearHighlights() noexcept {
    highlightedPath_.clear();
    highlightedSubtree_.clear();
    hasLcaHighlight_ = false;
}

bool TreeCanvas::consumeRightClickedNode(int& outKey) noexcept {
    if (!hasRightClickedKey_) {
        return false;
    }
    outKey = rightClickedKey_;
    hasRightClickedKey_ = false;
    return true;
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

bool TreeCanvas::findAnimatedPos(int key,
                                 float& outX,
                                 float& outY,
                                 float& outSpawnT,
                                 float& outHoverT) const noexcept {
    for (std::size_t i = 0; i < animatedPositions_.size(); ++i) {
        if (animatedPositions_[i].key == key) {
            outX = animatedPositions_[i].currentX;
            outY = animatedPositions_[i].currentY;
            outSpawnT = animatedPositions_[i].spawnT;
            outHoverT = animatedPositions_[i].hoverT;
            return true;
        }
    }
    return false;
}

void TreeCanvas::zoomAroundCenter(float factor, const ImVec2& canvasSize) {
    const float oldZoom = targetZoom_;
    targetZoom_ *= factor;
    if (targetZoom_ < 0.25f) {
        targetZoom_ = 0.25f;
    } else if (targetZoom_ > 3.0f) {
        targetZoom_ = 3.0f;
    }
    const float cx = canvasSize.x * 0.5f;
    const float cy = canvasSize.y * 0.5f;
    const float worldX = (cx - targetPanX_) / oldZoom;
    const float worldY = (cy - targetPanY_) / oldZoom;
    targetPanX_ = cx - worldX * targetZoom_;
    targetPanY_ = cy - worldY * targetZoom_;
}

void TreeCanvas::drawDotGrid(ImDrawList* drawList,
                             const ImVec2& origin,
                             const ImVec2& size,
                             ImU32 dotColor) const {
    float step = 24.0f * zoom_;
    while (step < 16.0f) {
        step *= 2.0f;
    }

    float offsetX = std::fmod(panX_, step);
    if (offsetX < 0.0f) {
        offsetX += step;
    }
    float offsetY = std::fmod(panY_, step);
    if (offsetY < 0.0f) {
        offsetY += step;
    }

    const float dotRadius = (zoom_ > 0.8f) ? 1.15f : 0.9f;
    for (float x = origin.x + offsetX; x < origin.x + size.x; x += step) {
        for (float y = origin.y + offsetY; y < origin.y + size.y; y += step) {
            drawList->AddRectFilled(
                ImVec2(x - dotRadius, y - dotRadius), ImVec2(x + dotRadius, y + dotRadius), dotColor);
        }
    }
}

} // namespace arboris
