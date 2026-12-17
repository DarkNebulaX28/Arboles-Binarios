#ifndef ARBORIS_WINDOW_MANAGER_HPP
#define ARBORIS_WINDOW_MANAGER_HPP

#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"
#include "Visualization/AnimationController.hpp"
#include "Visualization/ThemePalette.hpp"
#include "Visualization/TreeCanvas.hpp"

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

    BinarySearchTree& tree() noexcept;

private:
    void update();
    void renderUI();

    int width_;
    int height_;
    std::string title_;
    ThemeKind theme_;
    bool debugMode_;
    GLFWwindow* window_ = nullptr;
    bool isRunning_ = false;

    BinarySearchTree tree_;
    AnimationController animation_;
    TreeCanvas canvas_;
};

} // namespace arboris

#endif // ARBORIS_WINDOW_MANAGER_HPP
