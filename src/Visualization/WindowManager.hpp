#ifndef ARBORIS_WINDOW_MANAGER_HPP
#define ARBORIS_WINDOW_MANAGER_HPP

#include "Persistence/AcademicPresets.hpp"
#include "Persistence/ITreeRepository.hpp"
#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"
#include "Visualization/AnimationController.hpp"
#include "Visualization/ThemePalette.hpp"
#include "Visualization/TreeCanvas.hpp"
#include "Visualization/UiComponents.hpp"

#include <string>

struct GLFWwindow;

namespace arboris {

class WindowManager {
public:
    WindowManager(int width,
                  int height,
                  const std::string& title,
                  ThemeKind initialTheme = ThemeKind::Dark,
                  bool debugMode = false);
    ~WindowManager();

    WindowManager(const WindowManager&) = delete;
    WindowManager& operator=(const WindowManager&) = delete;

    bool initialize();
    void run();
    void shutdown();

    void loadTreeData(const SavedTreeData& data, const std::string& statusText);
    BinarySearchTree& tree() noexcept;

private:
    void update();
    void renderUI();
    void handleKeyboardShortcuts(const ImVec2& canvasSize);

    void renderTopBar(float width, float height, const ImVec2& pos);
    void renderOperationsPanel(float width,
                               float height,
                               const ImVec2& pos,
                               const ImVec2& canvasSize);
    void renderBuildTab(const ThemeColors& colors, const ImVec2& canvasSize);
    void renderExploreTab(const ThemeColors& colors);
    void renderFileTab(const ThemeColors& colors);

    void renderCanvasZone(float width, float height, const ImVec2& pos);
    void renderPlayerBar(float width, float height, const ImVec2& pos);
    void renderModals(const ImVec2& canvasSize);

    void handleInsertInput();
    void handleInsertOneRandom();
    void handleRemoveRequest(int key);
    void executeRemoveWithStrategy(int key, TwoChildDeletionStrategy strategy);
    void setStatus(const std::string& message, bool isError);
    void logDebugTrace(const std::string& label, const DynamicArray<AnimationStep>& trace) const;

    int width_;
    int height_;
    std::string title_;
    ThemeKind theme_;
    FontSet fonts_;
    bool debugMode_;
    GLFWwindow* window_ = nullptr;
    bool isRunning_ = false;

    BinarySearchTree tree_;
    AnimationController animation_;
    TreeCanvas canvas_;
    ToastState toast_;
    DynamicArray<TreePreset> presets_;
    int selectedPresetIndex_ = -1;
    int activeSidebarTab_ = 0;

    char inputBuffer_[256] = "50, 25, 75, 10";
    char searchBuffer_[64] = "";
    char filePathBuffer_[256] = "mi_arbol.arboris";
    int randomCount_ = 12;

    std::string statusMessage_ =
        "Modo AVL activo (balanceo automático). Ingresa valores o carga un ejemplo.";
    bool statusIsError_ = false;

    bool openAvlConfirmModal_ = false;
    bool openHelpModal_ = false;
    bool openTwoChildModal_ = false;
    int pendingDeleteKey_ = 0;
    int pendingPredecessor_ = 0;
    int pendingSuccessor_ = 0;

    ImVec2 lastCanvasSize_{900.0f, 600.0f};
};

} // namespace arboris

#endif // ARBORIS_WINDOW_MANAGER_HPP
