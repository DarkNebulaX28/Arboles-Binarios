#ifndef ARBORIS_WINDOW_MANAGER_HPP
#define ARBORIS_WINDOW_MANAGER_HPP

#include <string>

struct GLFWwindow;

namespace arboris {

class WindowManager {
public:
    WindowManager(int width, int height, const std::string& title);
    ~WindowManager();

    WindowManager(const WindowManager&) = delete;
    WindowManager& operator=(const WindowManager&) = delete;

    bool initialize();
    void run();
    void shutdown();

private:
    int width_;
    int height_;
    std::string title_;
    GLFWwindow* window_;
    bool isRunning_;

    void update();
    void renderUI();
};

}

#endif
