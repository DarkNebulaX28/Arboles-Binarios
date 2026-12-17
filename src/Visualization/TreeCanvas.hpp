#ifndef ARBORIS_TREE_CANVAS_HPP
#define ARBORIS_TREE_CANVAS_HPP

#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"
#include "TreeCore/Structures/DynamicArray.hpp"
#include "TreeLayout/TreeLayout.hpp"
#include "Visualization/AnimationController.hpp"
#include "Visualization/ThemePalette.hpp"

#include "imgui.h"

namespace arboris {

/// Lienzo 2D interactivo en ImDrawList con curvas Bezier, puntos, pan, zoom e interpolacion.
class TreeCanvas {
public:
    void syncLayout(const BinaryNode* root, float speedMultiplier = 1.0f);
    void updateAnimation(float deltaSeconds);

    void centerView(const ImVec2& canvasSize);
    void zoomIn(const ImVec2& canvasSize);
    void zoomOut(const ImVec2& canvasSize);
    int zoomPercent() const noexcept;

    void render(const BinarySearchTree& tree,
                const AnimationController& animation,
                const ThemeColors& colors,
                const FontSet& fonts,
                const ImVec2& canvasPos,
                const ImVec2& canvasSize);

    bool hasSelectedKey() const noexcept;
    int selectedKey() const noexcept;
    void clearSelection() noexcept;

private:
    struct AnimatedNodePos {
        int key = 0;
        float startX = 0.0f;
        float startY = 0.0f;
        float currentX = 0.0f;
        float currentY = 0.0f;
        float targetX = 0.0f;
        float targetY = 0.0f;
    };

    bool findAnimatedPos(int key, float& outX, float& outY) const noexcept;
    void zoomAroundCenter(float factor, const ImVec2& canvasSize);
    void drawDotGrid(ImDrawList* drawList,
                     const ImVec2& origin,
                     const ImVec2& size,
                     ImU32 dotColor) const;

    TreeLayout layoutEngine_{74.0f, 94.0f};
    DynamicArray<FlatLayoutNode> targetNodes_;
    DynamicArray<AnimatedNodePos> animatedPositions_;

    float panX_ = 0.0f;
    float panY_ = 80.0f;
    float zoom_ = 1.0f;
    bool needsInitialCenter_ = true;

    float transitionElapsed_ = 1.0f;
    float transitionDuration_ = 0.32f;

    bool hasSelectedKey_ = false;
    int selectedKey_ = 0;
};

} // namespace arboris

#endif // ARBORIS_TREE_CANVAS_HPP
