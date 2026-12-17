#include "Visualization/SplashIntro.hpp"

#include <cmath>

namespace arboris {

namespace {

constexpr float kTotalDuration = 2.45f;
constexpr float kDissolveStart = 1.90f;
constexpr float kSkipDissolveDuration = 0.25f;
constexpr float kTwoPi = 6.2831853f;

float clamp01(float t) noexcept {
    if (t <= 0.0f) {
        return 0.0f;
    }
    if (t >= 1.0f) {
        return 1.0f;
    }
    return t;
}

float smoothStep(float edge0, float edge1, float x) noexcept {
    const float t = clamp01((x - edge0) / (edge1 - edge0));
    return t * t * (3.0f - 2.0f * t);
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

ImU32 rgba(int r, int g, int b, float alpha) noexcept {
    int a = static_cast<int>(alpha * 255.0f);
    if (a < 0) {
        a = 0;
    } else if (a > 255) {
        a = 255;
    }
    return IM_COL32(r, g, b, a);
}

ImVec2 evalCubic(const ImVec2& p0,
                 const ImVec2& p1,
                 const ImVec2& p2,
                 const ImVec2& p3,
                 float t) noexcept {
    const float u = 1.0f - t;
    const float tt = t * t;
    const float uu = u * u;
    return ImVec2(uu * u * p0.x + 3.0f * uu * t * p1.x + 3.0f * u * tt * p2.x + tt * t * p3.x,
                  uu * u * p0.y + 3.0f * uu * t * p1.y + 3.0f * u * tt * p2.y + tt * t * p3.y);
}

void drawPartialCubic(ImDrawList* drawList,
                      const ImVec2& p0,
                      const ImVec2& p1,
                      const ImVec2& p2,
                      const ImVec2& p3,
                      float progress,
                      ImU32 glowCol,
                      ImU32 coreCol,
                      ImU32 filamentCol,
                      float thickness,
                      float alpha) {
    const float p = clamp01(progress);
    if (p <= 0.001f || alpha <= 0.01f) {
        return;
    }

    constexpr int kSteps = 16;
    const int activeSteps = static_cast<int>(std::ceil(p * static_cast<float>(kSteps)));
    ImVec2 prev = p0;
    for (int i = 1; i <= activeSteps; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(kSteps);
        if (t > p) {
            t = p;
        }
        const ImVec2 next = evalCubic(p0, p1, p2, p3, t);
        drawList->AddLine(prev, next, (glowCol & 0x00FFFFFFU) | (rgba(0, 0, 0, alpha * 0.28f) & 0xFF000000U), thickness + 5.0f);
        drawList->AddLine(prev, next, (coreCol & 0x00FFFFFFU) | (rgba(0, 0, 0, alpha) & 0xFF000000U), thickness);
        drawList->AddLine(prev, next, (filamentCol & 0x00FFFFFFU) | (rgba(0, 0, 0, alpha * 0.78f) & 0xFF000000U), thickness * 0.24f);
        prev = next;
    }

    if (p < 0.99f) {
        drawList->AddCircleFilled(prev, thickness * 0.85f, (filamentCol & 0x00FFFFFFU) | (rgba(0, 0, 0, alpha * 0.45f) & 0xFF000000U), 16);
        drawList->AddCircleFilled(prev, thickness * 0.42f, rgba(248, 250, 252, alpha), 12);
    }
}

void drawCornerBrackets(ImDrawList* drawList,
                        const ImVec2& minP,
                        const ImVec2& maxP,
                        float len,
                        ImU32 col,
                        float thickness) {
    drawList->AddLine(ImVec2(minP.x, minP.y + len), minP, col, thickness);
    drawList->AddLine(minP, ImVec2(minP.x + len, minP.y), col, thickness);

    drawList->AddLine(ImVec2(maxP.x - len, minP.y), ImVec2(maxP.x, minP.y), col, thickness);
    drawList->AddLine(ImVec2(maxP.x, minP.y), ImVec2(maxP.x, minP.y + len), col, thickness);

    drawList->AddLine(ImVec2(minP.x, maxP.y - len), ImVec2(minP.x, maxP.y), col, thickness);
    drawList->AddLine(ImVec2(minP.x, maxP.y), ImVec2(minP.x + len, maxP.y), col, thickness);

    drawList->AddLine(ImVec2(maxP.x - len, maxP.y), maxP, col, thickness);
    drawList->AddLine(maxP, ImVec2(maxP.x, maxP.y - len), col, thickness);
}

}

void SplashIntro::start() noexcept {
    elapsed_ = 0.0f;
    active_ = true;
    skipRequested_ = false;
    skipStartElapsed_ = 0.0f;
}

void SplashIntro::update(float dt) noexcept {
    if (!active_) {
        return;
    }
    const float safeDt = (dt > 0.05f) ? 0.05f : (dt < 0.0f ? 0.0f : dt);
    if (skipRequested_) {
        elapsed_ += safeDt * ((kTotalDuration - kDissolveStart) / kSkipDissolveDuration);
    } else {
        elapsed_ += safeDt;
    }
    if (elapsed_ >= kTotalDuration) {
        elapsed_ = kTotalDuration;
        active_ = false;
    }
}

void SplashIntro::skip() noexcept {
    if (!active_ || skipRequested_) {
        return;
    }
    skipRequested_ = true;
    skipStartElapsed_ = elapsed_;
    if (elapsed_ < kDissolveStart) {
        elapsed_ = kDissolveStart;
    }
}

bool SplashIntro::isActive() const noexcept {
    return active_;
}

void SplashIntro::render(const ImVec2& viewportPos,
                         const ImVec2& viewportSize,
                         const FontSet& fonts) {
    if (!active_) {
        return;
    }

    ImDrawList* drawList = ImGui::GetForegroundDrawList();
    const ImVec2 vpMax(viewportPos.x + viewportSize.x, viewportPos.y + viewportSize.y);
    const ImVec2 center(viewportPos.x + viewportSize.x * 0.5f,
                        viewportPos.y + viewportSize.y * 0.46f);

    float masterAlpha = 1.0f;
    float dissolveScale = 1.0f;
    if (elapsed_ >= kDissolveStart) {
        const float dtDissolve =
            clamp01((elapsed_ - kDissolveStart) / (kTotalDuration - kDissolveStart));
        const float eased = easeOutCubic(dtDissolve);
        masterAlpha = 1.0f - eased;
        dissolveScale = 1.0f + eased * 0.035f;
    }
    if (masterAlpha <= 0.01f) {
        return;
    }

    drawList->AddRectFilled(viewportPos, vpMax, rgba(5, 7, 11, masterAlpha * 0.98f));

    const float waveRadius = easeOutCubic(clamp01(elapsed_ / 0.72f)) * 540.0f;
    constexpr float kGridStep = 34.0f;
    const float startX = viewportPos.x + std::fmod(viewportSize.x * 0.5f, kGridStep);
    const float startY = viewportPos.y + std::fmod(viewportSize.y * 0.46f, kGridStep);
    for (float gx = startX; gx < vpMax.x; gx += kGridStep) {
        for (float gy = startY; gy < vpMax.y; gy += kGridStep) {
            const float dx = gx - center.x;
            const float dy = gy - center.y;
            const float dist = std::sqrt(dx * dx + dy * dy);
            if (dist < waveRadius) {
                const float falloff = 1.0f - clamp01(dist / 520.0f);
                const float ringBoost =
                    1.0f - clamp01(std::fabs(dist - waveRadius) / 56.0f);
                const float a = (0.14f * falloff + 0.36f * ringBoost) * masterAlpha;
                drawList->AddRectFilled(ImVec2(gx - 1.0f, gy - 1.0f),
                                        ImVec2(gx + 1.0f, gy + 1.0f),
                                        rgba(52, 211, 153, a));
            }
        }
    }

    if (elapsed_ >= 0.04f && elapsed_ <= 0.65f) {
        const float scanT = easeOutCubic((elapsed_ - 0.04f) / 0.61f);
        const float scanY = viewportPos.y + scanT * viewportSize.y;
        const float scanAlpha = (1.0f - std::fabs(scanT - 0.5f) * 1.4f) * masterAlpha;
        if (scanAlpha > 0.01f) {
            drawList->AddRectFilledMultiColor(
                ImVec2(viewportPos.x, scanY - 36.0f),
                ImVec2(vpMax.x, scanY),
                rgba(16, 185, 129, 0.0f),
                rgba(16, 185, 129, 0.0f),
                rgba(16, 185, 129, 0.22f * scanAlpha),
                rgba(16, 185, 129, 0.22f * scanAlpha));
            drawList->AddLine(ImVec2(viewportPos.x, scanY),
                              ImVec2(vpMax.x, scanY),
                              rgba(110, 231, 183, 0.85f * scanAlpha),
                              2.0f);
        }
    }

    const float hudRingT = easeOutCubic(clamp01(elapsed_ / 0.95f));
    const float ringSpin = elapsed_ * 0.65f;
    const float outerHudR = (158.0f + 16.0f * (1.0f - hudRingT)) * dissolveScale;
    const float innerHudR = (128.0f + 10.0f * (1.0f - hudRingT)) * dissolveScale;
    drawList->AddCircle(
        center, outerHudR, rgba(16, 185, 129, 0.14f * hudRingT * masterAlpha), 64, 1.2f);
    drawList->AddCircle(
        center, innerHudR, rgba(6, 182, 212, 0.12f * hudRingT * masterAlpha), 64, 1.0f);

    for (int seg = 0; seg < 4; ++seg) {
        const float a0 = ringSpin + static_cast<float>(seg) * (kTwoPi * 0.25f) + 0.18f;
        const float a1 = a0 + 0.55f;
        drawList->PathClear();
        drawList->PathArcTo(center, outerHudR + 8.0f, a0, a1, 14);
        drawList->PathStroke(rgba(52, 211, 153, 0.35f * hudRingT * masterAlpha), 0, 1.8f);
    }

    const float sqAppear = smoothStep(0.18f, 0.58f, elapsed_);
    const float sqSpring = easeOutBack(sqAppear);
    const float sqSize = 188.0f * sqSpring * dissolveScale;
    const float halfSq = sqSize * 0.5f;
    const ImVec2 sqMin(center.x - halfSq, center.y - halfSq);
    const ImVec2 sqMax(center.x + halfSq, center.y + halfSq);

    if (sqAppear > 0.01f) {
        const float sqAlpha = clamp01(sqAppear * 1.4f) * masterAlpha;
        drawList->AddCircleFilled(
            center, halfSq * 1.28f, rgba(16, 185, 129, 0.10f * sqAlpha), 48);
        drawList->AddRectFilled(
            sqMin, sqMax, rgba(12, 16, 24, 0.96f * sqAlpha), 42.0f * sqSpring * dissolveScale);
        drawList->AddRect(sqMin,
                          sqMax,
                          rgba(52, 211, 153, 0.58f * sqAlpha),
                          42.0f * sqSpring * dissolveScale,
                          0,
                          2.0f);

        const float brPad = 14.0f * dissolveScale;
        drawCornerBrackets(drawList,
                           ImVec2(sqMin.x - brPad, sqMin.y - brPad),
                           ImVec2(sqMax.x + brPad, sqMax.y + brPad),
                           16.0f * dissolveScale,
                           rgba(6, 182, 212, 0.55f * sqAlpha),
                           1.8f);
    }

    const float u = (sqSize / 512.0f);
    auto toSplash = [&](float lx, float ly) -> ImVec2 {
        return ImVec2(center.x + (lx - 256.0f) * u, center.y + (ly - 256.0f) * u);
    };

    const ImVec2 pRoot = toSplash(256.0f, 134.0f);
    const ImVec2 pMidL = toSplash(156.0f, 274.0f);
    const ImVec2 pMidR = toSplash(356.0f, 274.0f);
    const ImVec2 pDiamond = toSplash(256.0f, 274.0f);
    const ImVec2 pLeaf1 = toSplash(92.0f, 396.0f);
    const ImVec2 pLeaf2 = toSplash(202.0f, 396.0f);
    const ImVec2 pLeaf3 = toSplash(310.0f, 396.0f);
    const ImVec2 pLeaf4 = toSplash(420.0f, 396.0f);

    const float legProg = smoothStep(0.52f, 0.92f, elapsed_);
    drawPartialCubic(drawList,
                     pRoot,
                     toSplash(216.0f, 186.0f),
                     toSplash(188.0f, 224.0f),
                     pMidL,
                     legProg,
                     IM_COL32(16, 185, 129, 255),
                     IM_COL32(16, 185, 129, 255),
                     IM_COL32(209, 250, 229, 255),
                     8.5f * dissolveScale,
                     masterAlpha);
    drawPartialCubic(drawList,
                     pRoot,
                     toSplash(296.0f, 186.0f),
                     toSplash(324.0f, 224.0f),
                     pMidR,
                     legProg,
                     IM_COL32(16, 185, 129, 255),
                     IM_COL32(16, 185, 129, 255),
                     IM_COL32(209, 250, 229, 255),
                     8.5f * dissolveScale,
                     masterAlpha);

    const float barProg = smoothStep(0.95f, 1.18f, elapsed_);
    if (barProg > 0.01f) {
        const ImVec2 bL(pDiamond.x - (pDiamond.x - pMidL.x) * barProg, pDiamond.y);
        const ImVec2 bR(pDiamond.x + (pMidR.x - pDiamond.x) * barProg, pDiamond.y);
        drawList->AddLine(bL, bR, rgba(16, 185, 129, 0.35f * masterAlpha), 11.0f * dissolveScale);
        drawList->AddLine(bL, bR, rgba(16, 185, 129, masterAlpha), 6.5f * dissolveScale);
        drawList->AddLine(bL, bR, rgba(209, 250, 229, 0.72f * masterAlpha), 1.8f * dissolveScale);
    }

    const float subProg = smoothStep(1.05f, 1.38f, elapsed_);
    drawPartialCubic(drawList,
                     pMidL,
                     toSplash(130.0f, 326.0f),
                     toSplash(110.0f, 360.0f),
                     pLeaf1,
                     subProg,
                     IM_COL32(6, 182, 212, 255),
                     IM_COL32(6, 182, 212, 255),
                     IM_COL32(207, 250, 254, 255),
                     7.0f * dissolveScale,
                     masterAlpha);
    drawPartialCubic(drawList,
                     pMidL,
                     toSplash(174.0f, 326.0f),
                     toSplash(190.0f, 360.0f),
                     pLeaf2,
                     subProg,
                     IM_COL32(6, 182, 212, 255),
                     IM_COL32(6, 182, 212, 255),
                     IM_COL32(207, 250, 254, 255),
                     7.0f * dissolveScale,
                     masterAlpha);
    drawPartialCubic(drawList,
                     pMidR,
                     toSplash(338.0f, 326.0f),
                     toSplash(322.0f, 360.0f),
                     pLeaf3,
                     subProg,
                     IM_COL32(6, 182, 212, 255),
                     IM_COL32(6, 182, 212, 255),
                     IM_COL32(207, 250, 254, 255),
                     7.0f * dissolveScale,
                     masterAlpha);
    drawPartialCubic(drawList,
                     pMidR,
                     toSplash(382.0f, 326.0f),
                     toSplash(402.0f, 360.0f),
                     pLeaf4,
                     subProg,
                     IM_COL32(6, 182, 212, 255),
                     IM_COL32(6, 182, 212, 255),
                     IM_COL32(207, 250, 254, 255),
                     7.0f * dissolveScale,
                     masterAlpha);

    const float rootT = smoothStep(0.36f, 0.60f, elapsed_);
    if (rootT > 0.01f) {
        const float rScale = easeOutBack(rootT);
        const float rOuter = 15.5f * rScale * dissolveScale;
        const float rInner = 8.0f * rScale * dissolveScale;
        drawList->AddCircleFilled(pRoot, rOuter + 7.0f, rgba(16, 185, 129, 0.25f * masterAlpha), 32);
        drawList->AddCircleFilled(pRoot, rOuter, rgba(16, 185, 129, masterAlpha), 32);
        drawList->AddCircleFilled(pRoot, rInner, rgba(8, 12, 18, masterAlpha), 24);
        drawList->AddCircleFilled(pRoot, 2.6f * dissolveScale, rgba(167, 243, 208, masterAlpha), 16);

        const float rootWave = clamp01((elapsed_ - 0.36f) / 0.50f);
        if (rootWave > 0.0f && rootWave < 1.0f) {
            drawList->AddCircle(pRoot,
                                rOuter + easeOutCubic(rootWave) * 34.0f,
                                rgba(52, 211, 153, (1.0f - rootWave) * 0.75f * masterAlpha),
                                32,
                                2.0f);
        }
    }

    const float midT = smoothStep(0.80f, 1.02f, elapsed_);
    if (midT > 0.01f) {
        const float mScale = easeOutBack(midT);
        const float mOuter = 13.5f * mScale * dissolveScale;
        const float mInner = 6.8f * mScale * dissolveScale;
        const ImVec2 mids[2] = {pMidL, pMidR};
        for (int i = 0; i < 2; ++i) {
            drawList->AddCircleFilled(mids[i], mOuter + 5.0f, rgba(16, 185, 129, 0.22f * masterAlpha), 28);
            drawList->AddCircleFilled(mids[i], mOuter, rgba(16, 185, 129, masterAlpha), 28);
            drawList->AddCircleFilled(mids[i], mInner, rgba(8, 12, 18, masterAlpha), 24);
            drawList->AddCircleFilled(mids[i], 2.0f * dissolveScale, rgba(167, 243, 208, masterAlpha), 12);
        }
    }

    const float diaT = smoothStep(0.98f, 1.18f, elapsed_);
    if (diaT > 0.01f) {
        const float dSz = 10.5f * easeOutBack(diaT) * dissolveScale;
        const ImVec2 dTop(pDiamond.x, pDiamond.y - dSz);
        const ImVec2 dRight(pDiamond.x + dSz, pDiamond.y);
        const ImVec2 dBot(pDiamond.x, pDiamond.y + dSz);
        const ImVec2 dLeft(pDiamond.x - dSz, pDiamond.y);
        drawList->AddCircleFilled(pDiamond, dSz * 1.5f, rgba(245, 158, 11, 0.28f * masterAlpha), 24);
        drawList->AddTriangleFilled(dTop, pDiamond, dLeft, rgba(254, 240, 138, masterAlpha));
        drawList->AddTriangleFilled(dTop, dRight, pDiamond, rgba(251, 191, 36, masterAlpha));
        drawList->AddTriangleFilled(dLeft, pDiamond, dBot, rgba(217, 119, 6, masterAlpha));
        drawList->AddTriangleFilled(dRight, dBot, pDiamond, rgba(180, 83, 9, masterAlpha));
    }

    const float leafT = smoothStep(1.26f, 1.52f, elapsed_);
    if (leafT > 0.01f) {
        const float lScale = easeOutBack(leafT);
        const float lRad = 10.5f * lScale * dissolveScale;
        const ImVec2 leaves[4] = {pLeaf1, pLeaf2, pLeaf3, pLeaf4};
        for (int i = 0; i < 4; ++i) {
            drawList->AddCircleFilled(leaves[i], lRad + 5.0f, rgba(6, 182, 212, 0.24f * masterAlpha), 24);
            drawList->AddCircleFilled(leaves[i], lRad, rgba(6, 182, 212, masterAlpha), 24);
            drawList->AddCircle(leaves[i], lRad, rgba(165, 243, 252, 0.8f * masterAlpha), 24, 1.2f);
            drawList->AddCircleFilled(
                ImVec2(leaves[i].x - lRad * 0.32f, leaves[i].y - lRad * 0.32f),
                lRad * 0.26f,
                rgba(255, 255, 255, 0.65f * masterAlpha),
                12);
        }
    }

    const float arcT = smoothStep(1.20f, 1.66f, elapsed_);
    if (arcT > 0.01f) {
        const float arcR = 25.0f * dissolveScale;
        const float aStart = -2.65f;
        const float aEnd = aStart + (2.15f * easeOutCubic(arcT));
        drawList->PathClear();
        drawList->PathArcTo(pRoot, arcR, aStart, aEnd, 18);
        drawList->PathStroke(rgba(245, 158, 11, 0.30f * masterAlpha), 0, 9.0f * dissolveScale);
        drawList->PathClear();
        drawList->PathArcTo(pRoot, arcR, aStart, aEnd, 18);
        drawList->PathStroke(rgba(251, 191, 36, masterAlpha), 0, 5.0f * dissolveScale);

        const ImVec2 tip(pRoot.x + std::cos(aEnd) * arcR, pRoot.y + std::sin(aEnd) * arcR);
        drawList->AddCircleFilled(tip, 4.0f * dissolveScale, rgba(254, 249, 195, masterAlpha), 14);
    }

    const float textT = smoothStep(1.36f, 1.82f, elapsed_);
    if (textT > 0.01f) {
        const float textAlpha = easeOutCubic(textT) * masterAlpha;
        const float slideY = (1.0f - easeOutCubic(textT)) * 14.0f;

        const char* brandText = "A R B O R I S";
        ImFont* titleFont = (fonts.bold != nullptr) ? fonts.bold : ImGui::GetFont();
        const float titleSize = 24.0f;
        const ImVec2 brandSz = titleFont->CalcTextSizeA(titleSize, FLT_MAX, 0.0f, brandText);
        const ImVec2 brandPos(center.x - brandSz.x * 0.5f,
                              sqMax.y + 26.0f + slideY);
        drawList->AddText(titleFont, titleSize, brandPos, rgba(241, 245, 249, textAlpha), brandText);

        const float barW = 220.0f * easeOutCubic(textT);
        const float barY = brandPos.y + brandSz.y + 10.0f;
        drawList->AddRectFilledMultiColor(
            ImVec2(center.x - barW * 0.5f, barY),
            ImVec2(center.x + barW * 0.5f, barY + 3.0f),
            rgba(16, 185, 129, textAlpha),
            rgba(6, 182, 212, textAlpha),
            rgba(6, 182, 212, textAlpha),
            rgba(16, 185, 129, textAlpha));

        if (fonts.monoSmall != nullptr) {
            ImGui::PushFont(fonts.monoSmall);
        }
        const char* subText = "ABB · AVL VISUAL ENGINE  v2.0";
        const ImVec2 subSz = ImGui::CalcTextSize(subText);
        drawList->AddText(ImVec2(center.x - subSz.x * 0.5f, barY + 12.0f),
                          rgba(148, 163, 184, 0.92f * textAlpha),
                          subText);

        const char* skipText = "Clic o Espacio para omitir";
        const ImVec2 skipSz = ImGui::CalcTextSize(skipText);
        drawList->AddText(ImVec2(center.x - skipSz.x * 0.5f, vpMax.y - 34.0f),
                          rgba(100, 116, 139, 0.72f * masterAlpha),
                          skipText);
        if (fonts.monoSmall != nullptr) {
            ImGui::PopFont();
        }
    }
}

}
