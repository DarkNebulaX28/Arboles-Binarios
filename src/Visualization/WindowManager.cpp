#include "Visualization/WindowManager.hpp"

#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <iostream>

namespace arboris {

WindowManager::WindowManager(int width,
                             int height,
                             const std::string& title,
                             ThemeKind initialTheme,
                             bool debugMode)
    : width_(width),
      height_(height),
      title_(title),
      theme_(initialTheme),
      debugMode_(debugMode) {}

WindowManager::~WindowManager() {
    shutdown();
}

bool WindowManager::initialize() {
    if (!glfwInit()) {
        if (debugMode_) {
            std::cerr << "[debug] Error al inicializar GLFW.\n";
        }
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    window_ = glfwCreateWindow(width_, height_, title_.c_str(), nullptr, nullptr);
    if (window_ == nullptr) {
        if (debugMode_) {
            std::cerr << "[debug] Error al crear la ventana GLFW OpenGL 3.2+.\n";
        }
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;

    loadBestAvailableFont(16.0f);
    applyImGuiTheme(theme_);

    ImGui_ImplGlfw_InitForOpenGL(window_, true);
    ImGui_ImplOpenGL3_Init("#version 150");

    canvas_.syncLayout(tree_.root(), animation_.speed());
    isRunning_ = true;
    return true;
}

void WindowManager::run() {
    while (!glfwWindowShouldClose(window_) && isRunning_) {
        glfwPollEvents();
        update();
        renderUI();
        glfwSwapBuffers(window_);
    }
}

void WindowManager::shutdown() {
    if (window_ != nullptr) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(window_);
        glfwTerminate();
        window_ = nullptr;
        isRunning_ = false;
    }
}

BinarySearchTree& WindowManager::tree() noexcept {
    return tree_;
}

void WindowManager::update() {
    int displayW = 0;
    int displayH = 0;
    glfwGetFramebufferSize(window_, &displayW, &displayH);
    glViewport(0, 0, displayW, displayH);

    if (theme_ == ThemeKind::Light) {
        glClearColor(0.95f, 0.96f, 0.98f, 1.0f);
    } else {
        glClearColor(0.04f, 0.06f, 0.10f, 1.0f);
    }
    glClear(GL_COLOR_BUFFER_BIT);
}

void WindowManager::renderUI() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    const float dt = ImGui::GetIO().DeltaTime;
    animation_.update(dt);
    canvas_.updateAnimation(dt);

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const ImVec2 workPos = viewport->WorkPos;
    const ImVec2 workSize = viewport->WorkSize;
    constexpr float kTopBarH = 44.0f;
    constexpr float kBottomBarH = 92.0f;
    constexpr float kLeftPanelW = 290.0f;
    const float middleH = (workSize.y - kTopBarH - kBottomBarH > 100.0f)
                              ? (workSize.y - kTopBarH - kBottomBarH)
                              : 100.0f;

    const ImGuiWindowFlags fixedFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse;

    ImGui::SetNextWindowPos(workPos);
    ImGui::SetNextWindowSize(ImVec2(workSize.x, kTopBarH));
    ImGui::Begin("##TopBar", nullptr, fixedFlags | ImGuiWindowFlags_NoScrollbar);
    ImGui::Text("Arboris — Visualizador Interactivo de Árboles Binarios");
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(workPos.x, workPos.y + kTopBarH));
    ImGui::SetNextWindowSize(ImVec2(kLeftPanelW, middleH));
    ImGui::Begin("##OperationsPanel", nullptr, fixedFlags);
    ImGui::Text("Panel de Operaciones");
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(workPos.x + kLeftPanelW, workPos.y + kTopBarH));
    ImGui::SetNextWindowSize(ImVec2(workSize.x - kLeftPanelW, middleH));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("##CanvasPanel", nullptr, fixedFlags | ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleVar();
    const ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    const ImVec2 canvasSize = ImGui::GetContentRegionAvail();
    canvas_.render(tree_, animation_, getThemeColors(theme_), canvasPos, canvasSize);
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(workPos.x, workPos.y + kTopBarH + middleH));
    ImGui::SetNextWindowSize(ImVec2(workSize.x, kBottomBarH));
    ImGui::Begin("##PlayerBar", nullptr, fixedFlags);
    ImGui::Text("Reproductor de animaciones paso a paso");
    ImGui::End();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

} // namespace arboris
