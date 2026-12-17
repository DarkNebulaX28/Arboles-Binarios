#ifndef ARBORIS_TREE_CANVAS_HPP
#define ARBORIS_TREE_CANVAS_HPP

#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"
#include "TreeCore/Structures/DynamicArray.hpp"
#include "TreeLayout/TreeLayout.hpp"
#include "Visualization/AnimationController.hpp"
#include "Visualization/ThemePalette.hpp"

#include "imgui.h"

namespace arboris {

/// Lienzo 2D interactivo con camara suave, pop-in spring, ripples, glow y flujo en curvas Bezier.
class TreeCanvas {
public:
    void syncLayout(const BinaryNode* root, float speedMultiplier = 1.0f);
    void updateAnimation(float deltaSeconds);
    void triggerRipple(int key, ImU32 color, float duration = 0.58f);
    bool isAnimating() const noexcept;

    void centerView(const ImVec2& canvasSize);
    void zoomIn(const ImVec2& canvasSize);
    void zoomOut(const ImVec2& canvasSize);
    int zoomPercent() const noexcept;

    void render(const BinarySearchTree& tree,
                const AnimationController& animation,
                const ThemeColors& colors,
                const FontSet& fonts,
                const ImVec2& canvasPos,
                const ImVec2& canvasSize,
                const char* canvasId = "##ArborisCanvasArea");

    void setHighlightedPath(const DynamicArray<int>& pathKeys, int lcaKey, bool hasLca);
    void setHighlightedSubtree(const DynamicArray<int>& subtreeKeys);
    void clearHighlights() noexcept;

    bool consumeRightClickedNode(int& outKey) noexcept;
    bool hasSelectedKey() const noexcept;
    int selectedKey() const noexcept;
    void clearSelection() noexcept;

private:
    struct AnimatedNodePos {
        int key = 0;
        int parentIndex = -1;
        float startX = 0.0f;
        float startY = 0.0f;
        float currentX = 0.0f;
        float currentY = 0.0f;
        float targetX = 0.0f;
        float targetY = 0.0f;
        float spawnT = 1.0f;
        float hoverT = 0.0f;
    };

    struct NodeRipple {
        int key = 0;
        float age = 0.0f;
        float duration = 0.58f;
        ImU32 color = 0;
    };

    bool findAnimatedPos(int key, float& outX, float& outY, float& outSpawnT, float& outHoverT) const noexcept;
    void zoomAroundCenter(float factor, const ImVec2& canvasSize);
    void drawDotGrid(ImDrawList* drawList,
                     const ImVec2& origin,
                     const ImVec2& size,
                     ImU32 dotColor) const;

    TreeLayout layoutEngine_{76.0f, 98.0f};
    DynamicArray<FlatLayoutNode> targetNodes_;
    DynamicArray<AnimatedNodePos> animatedPositions_;
    DynamicArray<NodeRipple> ripples_;

    float panX_ = 0.0f;
    float panY_ = 90.0f;
    float zoom_ = 1.0f;
    float targetPanX_ = 0.0f;
    float targetPanY_ = 90.0f;
    float targetZoom_ = 1.0f;
    bool needsInitialCenter_ = true;

    float transitionElapsed_ = 1.0f;
    float transitionDuration_ = 0.32f;

    std::size_t lastStepTracked_ = static_cast<std::size_t>(-1);
    const AnimationStep* lastStepPtr_ = nullptr;

    bool hasSelectedKey_ = false;
    int selectedKey_ = 0;

    bool hasRightClickedKey_ = false;
    int rightClickedKey_ = 0;

    DynamicArray<int> highlightedPath_;
    DynamicArray<int> highlightedSubtree_;
    bool hasLcaHighlight_ = false;
    int lcaHighlightKey_ = 0;
};

} // namespace arboris

#endif // ARBORIS_TREE_CANVAS_HPP
