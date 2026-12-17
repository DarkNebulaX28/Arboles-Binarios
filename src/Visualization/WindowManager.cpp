#include "Visualization/WindowManager.hpp"

#include "App/CommandParser.hpp"
#include "InputValidation/InputValidator.hpp"
#include "Persistence/FileTreeRepository.hpp"
#include "Persistence/SvgExporter.hpp"
#include "TreeCore/GraphSearch/GraphSearch.hpp"
#include "TreeCore/Traversals/TreeTraversals.hpp"
#include "Visualization/AppIconData.hpp"
#include "Visualization/PseudocodeModel.hpp"
#include "Visualization/UiIcons.hpp"

#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <cstdio>
#include <iostream>

namespace arboris {

namespace {

std::string formatIntArray(const DynamicArray<int>& values) {
    if (values.isEmpty()) {
        return "[]";
    }
    std::string text = "[";
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i > 0) {
            text += ", ";
        }
        text += std::to_string(values[i]);
    }
    text += "]";
    return text;
}

const char* shortPresetLabel(std::size_t index, const std::string& fallback) noexcept {
    switch (index) {
    case 0:
        return "Árbol 7";
    case 1:
        return "Degenerado AVL";
    case 2:
        return "Rotación LL";
    case 3:
        return "Rotación RR";
    case 4:
        return "Rotación LR";
    case 5:
        return "Rotación RL";
    case 6:
        return "AVL 15";
    case 7:
        return "Raíz 2 hijos";
    default:
        return fallback.c_str();
    }
}

void removeKeyFromLog(DynamicArray<int>& log, int key) {
    for (std::size_t i = 0; i < log.size(); ++i) {
        if (log[i] == key) {
            for (std::size_t j = i; j + 1U < log.size(); ++j) {
                log[j] = log[j + 1U];
            }
            log.popBack();
            return;
        }
    }
}

void collectPreOrderKeys(const BinaryNode* node, DynamicArray<int>& out) {
    if (node == nullptr) {
        return;
    }
    out.pushBack(node->key);
    collectPreOrderKeys(node->left, out);
    collectPreOrderKeys(node->right, out);
}

}

WindowManager::WindowManager(int width,
                             int height,
                             const std::string& title,
                             ThemeKind initialTheme,
                             bool debugMode)
    : width_(width),
      height_(height),
      title_(title),
      theme_(initialTheme),
      debugMode_(debugMode),
      tree_(TreeMode::AutoAVL),
      presets_(getAcademicPresets()) {}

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

    GLFWimage appIcon;
    appIcon.width = kAppIconWidth;
    appIcon.height = kAppIconHeight;
    appIcon.pixels = const_cast<unsigned char*>(kAppIconRgba);
    glfwSetWindowIcon(window_, 1, &appIcon);

    if (debugMode_) {
        std::cerr << "[debug] Ventana GLFW inicializada (" << width_ << "x" << height_ << ").\n";
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;

    fonts_ = loadBestAvailableFont(15.5f);
    applyImGuiTheme(theme_);

    ImGui_ImplGlfw_InitForOpenGL(window_, true);
    ImGui_ImplOpenGL3_Init("#version 150");

    canvas_.syncLayout(tree_.root(), animation_.speed());
    compareCanvas_.syncLayout(shadowBst_.root(), animation_.speed());
    refreshTreeMetrics();
    lastInteractionTime_ = glfwGetTime();
    splash_.start();
    isRunning_ = true;
    return true;
}

void WindowManager::run() {
    while (!glfwWindowShouldClose(window_) && isRunning_) {
        if (glfwGetWindowAttrib(window_, GLFW_ICONIFIED)) {
            glfwWaitEvents();
            continue;
        }

        if (needsActiveRedraw()) {
            glfwPollEvents();
        } else {
            glfwWaitEventsTimeout(0.05);
        }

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

void WindowManager::loadTreeData(const SavedTreeData& data, const std::string& statusText) {
    history_.recordState(tree_, "Cargar árbol");
    pendingBatchKeys_.clear();
    pendingBatchIndex_ = 0;

    tree_.clear();
    tree_.setMode(data.mode);
    insertionOrder_.clear();
    canvas_.clearHighlights();
    canvas_.clearSelection();

    if (animateBatchGrowth_ && data.keys.size() > 1U && data.keys.size() <= 25U) {
        pendingBatchKeys_ = data.keys;
        pendingBatchIndex_ = 0;
        batchTimer_ = 0.0f;
        syncShadowBst();
        canvas_.syncLayout(tree_.root(), animation_.speed());
        setStatus(statusText + " (creciendo nodo a nodo)", ToastKind::Info);
        return;
    }

    DynamicArray<AnimationStep> combinedTrace;
    for (std::size_t i = 0; i < data.keys.size(); ++i) {
        const OperationResult<bool> res = tree_.insert(data.keys[i]);
        if (res.ok) {
            insertionOrder_.pushBack(data.keys[i]);
        }
        for (std::size_t j = 0; j < res.trace.size(); ++j) {
            combinedTrace.pushBack(res.trace[j]);
        }
    }

    if (!combinedTrace.isEmpty()) {
        const std::string traceTitle = (data.mode == TreeMode::AutoAVL)
                                           ? "Carga de árbol (AVL automático)"
                                           : "Carga de árbol (ABB manual)";
        animation_.loadTrace(traceTitle, combinedTrace, true);
        logDebugTrace(traceTitle, combinedTrace);
    } else {
        animation_.clear();
    }

    syncShadowBst();
    canvas_.syncLayout(tree_.root(), animation_.speed());
    canvas_.centerView(lastCanvasSize_);
    setStatus(statusText, ToastKind::Success);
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
        glClearColor(0.95f, 0.94f, 0.92f, 1.0f);
    } else {
        glClearColor(0.05f, 0.05f, 0.06f, 1.0f);
    }
    glClear(GL_COLOR_BUFFER_BIT);
}

void WindowManager::renderUI() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    const ImGuiIO& io = ImGui::GetIO();
    if (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f || io.MouseWheel != 0.0f ||
        ImGui::IsAnyMouseDown() || ImGui::IsAnyItemActive() ||
        !io.InputQueueCharacters.empty() || ImGui::IsKeyPressed(ImGuiKey_Space, false)) {
        lastInteractionTime_ = glfwGetTime();
    }

    const float dt = io.DeltaTime;
    splash_.update(dt);
    updateBatchGrowth(dt);
    animation_.update(dt);
    canvas_.updateAnimation(dt);
    if (compareMode_) {
        compareCanvas_.updateAnimation(dt);
    }
    toast_.update(dt);

    const AnimationStep* activeStep = animation_.currentStep();
    if (activeStep != lastNotifiedStep_) {
        lastNotifiedStep_ = activeStep;
        if (activeStep != nullptr && activeStep->kind == StepKind::NotFound) {
            toast_.show(activeStep->message, ToastKind::Error);
        }
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const ImVec2 workPos = viewport->WorkPos;
    const ImVec2 workSize = viewport->WorkSize;
    constexpr float kTopBarH = 52.0f;
    constexpr float kBottomBarH = 82.0f;
    constexpr float kLeftPanelW = 304.0f;
    const float pseudoW = showPseudocode_ ? 290.0f : 0.0f;
    const float middleH = (workSize.y - kTopBarH - kBottomBarH > 160.0f)
                              ? (workSize.y - kTopBarH - kBottomBarH)
                              : 160.0f;
    const float canvasW = (workSize.x - kLeftPanelW - pseudoW > 240.0f)
                              ? (workSize.x - kLeftPanelW - pseudoW)
                              : 240.0f;
    lastCanvasSize_ = ImVec2(canvasW, middleH);

    if (splash_.isActive()) {
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left) ||
            ImGui::IsKeyPressed(ImGuiKey_Space, false) ||
            ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            splash_.skip();
        }
    } else {
        handleKeyboardShortcuts(lastCanvasSize_);
    }

    renderTopBar(workSize.x, kTopBarH, workPos);
    renderOperationsPanel(
        kLeftPanelW, middleH, ImVec2(workPos.x, workPos.y + kTopBarH), lastCanvasSize_);
    renderCanvasZone(canvasW, middleH, ImVec2(workPos.x + kLeftPanelW, workPos.y + kTopBarH));
    if (showPseudocode_) {
        renderPseudocodeDrawer(
            pseudoW, middleH, ImVec2(workPos.x + kLeftPanelW + canvasW, workPos.y + kTopBarH));
    }
    renderPlayerBar(workSize.x, kBottomBarH, ImVec2(workPos.x, workPos.y + kTopBarH + middleH));
    renderModals(lastCanvasSize_);

    if (splash_.isActive()) {
        splash_.render(workPos, workSize, fonts_);
    }

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void WindowManager::updateBatchGrowth(float dt) {
    if (pendingBatchIndex_ >= pendingBatchKeys_.size()) {
        return;
    }

    batchTimer_ += dt * animation_.speed();
    constexpr float kBatchInterval = 0.42f;
    if (batchTimer_ < kBatchInterval) {
        return;
    }
    batchTimer_ = 0.0f;

    const int key = pendingBatchKeys_[pendingBatchIndex_++];
    const OperationResult<bool> res = tree_.insert(key);
    if (res.ok) {
        insertionOrder_.pushBack(key);
        animation_.loadTrace("Inserción en lote", res.trace, true);
        syncShadowBst();
        canvas_.syncLayout(tree_.root(), animation_.speed());
        canvas_.centerView(lastCanvasSize_);
    } else {
        setStatus(res.errorMessage, ToastKind::Error);
    }

    if (pendingBatchIndex_ >= pendingBatchKeys_.size()) {
        pendingBatchKeys_.clear();
        pendingBatchIndex_ = 0;
    }
}

void WindowManager::flushPendingBatch() {
    if (pendingBatchIndex_ >= pendingBatchKeys_.size()) {
        return;
    }
    while (pendingBatchIndex_ < pendingBatchKeys_.size()) {
        const int key = pendingBatchKeys_[pendingBatchIndex_++];
        if (tree_.insert(key).ok) {
            insertionOrder_.pushBack(key);
        }
    }
    pendingBatchKeys_.clear();
    pendingBatchIndex_ = 0;
    syncShadowBst();
    canvas_.syncLayout(tree_.root(), animation_.speed());
    canvas_.centerView(lastCanvasSize_);
}

void WindowManager::refreshTreeMetrics() noexcept {
    cachedTreeMetrics_ = tree_.metrics();
}

bool WindowManager::needsActiveRedraw() const noexcept {
    if (splash_.isActive() || animation_.isPlaying() || animation_.currentStep() != nullptr ||
        canvas_.isAnimating() || (compareMode_ && compareCanvas_.isAnimating()) ||
        toast_.visible || toast_.animT > 0.01f ||
        pendingBatchIndex_ < pendingBatchKeys_.size()) {
        return true;
    }
    return (glfwGetTime() - lastInteractionTime_) < 0.45;
}

void WindowManager::syncShadowBst() {
    refreshTreeMetrics();
    shadowBstDirty_ = true;
    if (!compareMode_) {
        return;
    }

    shadowBst_.clear();
    shadowBst_.setMode(TreeMode::StandardBST);
    if (insertionOrder_.isEmpty() && !tree_.isEmpty()) {
        collectPreOrderKeys(tree_.root(), insertionOrder_);
    }
    for (std::size_t i = 0; i < insertionOrder_.size(); ++i) {
        shadowBst_.insert(insertionOrder_[i]);
    }
    shadowBstDirty_ = false;
    cachedShadowMetrics_ = shadowBst_.metrics();
    compareCanvas_.syncLayout(shadowBst_.root(), animation_.speed());
    compareCanvas_.centerView(
        ImVec2(lastCanvasSize_.x * 0.5f, lastCanvasSize_.y));
}

void WindowManager::handleKeyboardShortcuts(const ImVec2& canvasSize) {
    const ImGuiIO& io = ImGui::GetIO();
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_K, false)) {
        openCommandPalette_ = true;
        focusCommandInput_ = true;
        return;
    }
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Z, false)) {
        handleUndo();
        return;
    }
    if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Y, false)) {
        handleRedo();
        return;
    }

    if (io.WantTextInput || openTwoChildModal_ || openAvlConfirmModal_ || openHelpModal_ ||
        openCommandPalette_) {
        return;
    }

    if (ImGui::IsKeyPressed(ImGuiKey_Space, false)) {
        animation_.togglePlayPause();
    } else if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true)) {
        animation_.stepBackward();
    } else if (ImGui::IsKeyPressed(ImGuiKey_RightArrow, true)) {
        animation_.stepForward();
    } else if (ImGui::IsKeyPressed(ImGuiKey_F, false) || ImGui::IsKeyPressed(ImGuiKey_0, false)) {
        canvas_.centerView(canvasSize);
    } else if (ImGui::IsKeyPressed(ImGuiKey_Delete, false) && canvas_.hasSelectedKey()) {
        handleRemoveRequest(canvas_.selectedKey());
    }
}

void WindowManager::renderTopBar(float width, float height, const ImVec2& pos) {
    const ThemeColors colors = getThemeColors(theme_);
    const ImGuiWindowFlags fixedFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                        ImGuiWindowFlags_NoScrollbar;
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(ImVec2(width, height));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 9.0f));
    ImGui::Begin("##TopBar", nullptr, fixedFlags);
    ImGui::PopStyleVar();

    const ImVec2 iconPos = ImGui::GetCursorScreenPos();
    drawBrandBadge(ImGui::GetWindowDrawList(), ImVec2(iconPos.x, iconPos.y + 3.0f), 28.0f, colors);
    ImGui::Dummy(ImVec2(28.0f, 34.0f));
    ImGui::SameLine(0.0f, 10.0f);

    if (fonts_.bold != nullptr) {
        ImGui::PushFont(fonts_.bold);
    }
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Arboris");
    if (fonts_.bold != nullptr) {
        ImGui::PopFont();
    }

    ImGui::SameLine(0.0f, 18.0f);
    ImGui::SetCursorScreenPos(ImVec2(ImGui::GetCursorScreenPos().x, pos.y + 10.0f));
    if (iconButton("##UndoBtn",
                   IconKind::Undo,
                   ButtonVariant::Ghost,
                   colors,
                   ImVec2(30.0f, 30.0f),
                   "Deshacer (Ctrl+Z)")) {
        handleUndo();
    }
    ImGui::SameLine(0.0f, 4.0f);
    if (iconButton("##RedoBtn",
                   IconKind::Redo,
                   ButtonVariant::Ghost,
                   colors,
                   ImVec2(30.0f, 30.0f),
                   "Rehacer (Ctrl+Y)")) {
        handleRedo();
    }

    const char* modeLabels[] = {"AVL Automático", "ABB Manual"};
    int modeTabIdx = (tree_.mode() == TreeMode::AutoAVL) ? 0 : 1;
    const float approxTabsW = 248.0f;
    const float centerX = pos.x + (width - approxTabsW) * 0.5f;
    if (centerX > ImGui::GetCursorScreenPos().x + 12.0f) {
        ImGui::SameLine();
        ImGui::SetCursorScreenPos(ImVec2(centerX, pos.y + 9.0f));
    } else {
        ImGui::SameLine(0.0f, 12.0f);
    }

    if (underlineTabs("##ModeTabs", modeLabels, 2, modeTabIdx, colors, fonts_)) {
        if (modeTabIdx == 0) {
            if (!cachedTreeMetrics_.isBalanced) {
                openAvlConfirmModal_ = true;
            } else {
                tree_.setMode(TreeMode::AutoAVL);
                setStatus("Modo AVL automático activado.", ToastKind::Success);
            }
        } else {
            tree_.setMode(TreeMode::StandardBST);
            setStatus("Modo cambiado a ABB manual (sin rotaciones automáticas).", ToastKind::Info);
        }
    }

    const float rightX = pos.x + width - 216.0f;
    ImGui::SameLine();
    ImGui::SetCursorScreenPos(ImVec2(rightX, pos.y + 10.0f));

    if (iconButton("##CompareBtn",
                   IconKind::SplitView,
                   compareMode_ ? ButtonVariant::Primary : ButtonVariant::Ghost,
                   colors,
                   ImVec2(32.0f, 32.0f),
                   "Comparar ABB vs AVL en vista dividida")) {
        compareMode_ = !compareMode_;
        if (compareMode_) {
            syncShadowBst();
            setStatus("Vista dividida ABB vs AVL activada.", ToastKind::Info);
        } else {
            canvas_.centerView(lastCanvasSize_);
        }
    }

    ImGui::SameLine(0.0f, 6.0f);
    if (iconButton("##PseudoBtn",
                   IconKind::Code,
                   showPseudocode_ ? ButtonVariant::Primary : ButtonVariant::Ghost,
                   colors,
                   ImVec2(32.0f, 32.0f),
                   "Mostrar / ocultar pseudocódigo sincronizado")) {
        showPseudocode_ = !showPseudocode_;
    }

    ImGui::SameLine(0.0f, 6.0f);
    if (iconButton("##CmdPaletteBtn",
                   IconKind::Terminal,
                   ButtonVariant::Ghost,
                   colors,
                   ImVec2(32.0f, 32.0f),
                   "Paleta de comandos rápida (Ctrl+K)")) {
        openCommandPalette_ = true;
        focusCommandInput_ = true;
    }

    ImGui::SameLine(0.0f, 6.0f);
    const IconKind themeIcon = (theme_ == ThemeKind::Dark) ? IconKind::Sun : IconKind::Moon;
    const char* themeTip =
        (theme_ == ThemeKind::Dark) ? "Cambiar a Tema Claro" : "Cambiar a Tema Oscuro";
    if (iconButton(
            "##ThemeBtn", themeIcon, ButtonVariant::Ghost, colors, ImVec2(32.0f, 32.0f), themeTip)) {
        theme_ = (theme_ == ThemeKind::Dark) ? ThemeKind::Light : ThemeKind::Dark;
        applyImGuiTheme(theme_);
    }

    ImGui::SameLine(0.0f, 6.0f);
    if (iconButton("##HelpBtn",
                   IconKind::Help,
                   ButtonVariant::Ghost,
                   colors,
                   ImVec2(32.0f, 32.0f),
                   "Atajos de teclado y leyenda")) {
        openHelpModal_ = true;
    }

    ImGui::End();
}

void WindowManager::renderOperationsPanel(float width,
                                          float height,
                                          const ImVec2& pos,
                                          const ImVec2& canvasSize) {
    const ThemeColors colors = getThemeColors(theme_);
    const ImGuiWindowFlags fixedFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse;
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(ImVec2(width, height));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 14.0f));
    ImGui::Begin("##OperationsPanel", nullptr, fixedFlags);
    ImGui::PopStyleVar();

    const float availW = ImGui::GetContentRegionAvail().x;
    const char* tabLabels[] = {"Construir", "Explorar", "Archivo"};
    const IconKind tabIcons[] = {IconKind::Build, IconKind::Explore, IconKind::Folder};
    sidebarTabs("##SidebarTabs", tabLabels, tabIcons, 3, activeSidebarTab_, colors, fonts_, availW);
    ImGui::Spacing();

    if (activeSidebarTab_ == 0) {
        renderBuildTab(colors, canvasSize);
    } else if (activeSidebarTab_ == 1) {
        renderExploreTab(colors);
    } else {
        renderFileTab(colors);
    }

    const float footerH = 42.0f;
    const float currentY = ImGui::GetCursorPosY();
    const float targetFooterY = height - footerH - 12.0f;
    if (targetFooterY > currentY) {
        ImGui::SetCursorPosY(targetFooterY);
    }

    ImGui::Separator();
    ImGui::Spacing();
    if (tree_.mode() == TreeMode::AutoAVL) {
        drawStatusPill("AVL automático activo", colors.stateFound, colors, fonts_);
    } else {
        if (styledButton("Balancear ahora", ButtonVariant::Success, colors, ImVec2(165.0f, 28.0f))) {
            history_.recordState(tree_, "Balancear árbol");
            const OperationResult<bool> res = tree_.balanceManually();
            refreshTreeMetrics();
            animation_.loadTrace("Balanceo manual O(n)", res.trace, true);
            canvas_.syncLayout(tree_.root(), animation_.speed());
            canvas_.centerView(canvasSize);
            setStatus("Árbol balanceado manualmente en O(n).", ToastKind::Success);
        }
    }

    ImGui::SameLine(availW - 64.0f);
    if (styledButton("Limpiar", ButtonVariant::Ghost, colors, ImVec2(72.0f, 28.0f))) {
        if (!tree_.isEmpty()) {
            history_.recordState(tree_, "Limpiar lienzo");
        }
        pendingBatchKeys_.clear();
        pendingBatchIndex_ = 0;
        tree_.clear();
        insertionOrder_.clear();
        syncShadowBst();
        animation_.clear();
        canvas_.clearHighlights();
        canvas_.clearSelection();
        selectedPresetIndex_ = -1;
        canvas_.syncLayout(tree_.root(), animation_.speed());
        setStatus("Lienzo limpiado.", ToastKind::Info);
    }

    ImGui::End();
}

void WindowManager::renderBuildTab(const ThemeColors& colors, const ImVec2& canvasSize) {
    if (fonts_.monoSmall != nullptr) {
        ImGui::PushFont(fonts_.monoSmall);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
    ImGui::TextUnformatted("Valores de nodos (individual o lote)");
    ImGui::PopStyleColor();
    if (fonts_.monoSmall != nullptr) {
        ImGui::PopFont();
    }

    ImGui::SetNextItemWidth(-1.0f);
    if (fonts_.monoBold != nullptr) {
        ImGui::PushFont(fonts_.monoBold);
    }
    const bool pressedEnter = ImGui::InputTextWithHint("##InsertInput",
                                                       "Ej: 50, 25, 75, 10",
                                                       inputBuffer_,
                                                       sizeof(inputBuffer_),
                                                       ImGuiInputTextFlags_EnterReturnsTrue);
    if (fonts_.monoBold != nullptr) {
        ImGui::PopFont();
    }

    const float availW = ImGui::GetContentRegionAvail().x;
    const float delBtnW = 34.0f;
    const float insertBtnW = availW - delBtnW - 6.0f;

    if (styledButton("+ Insertar", ButtonVariant::Primary, colors, ImVec2(insertBtnW, 32.0f)) ||
        pressedEnter) {
        handleInsertInput();
    }
    ImGui::SameLine(0.0f, 6.0f);
    if (iconButton("##DeleteInputBtn",
                   IconKind::Trash,
                   ButtonVariant::Danger,
                   colors,
                   ImVec2(delBtnW, 32.0f),
                   "Eliminar la clave escrita arriba")) {
        const OperationResult<int> parsed = parseSingleInteger(inputBuffer_);
        if (!parsed.ok) {
            setStatus(parsed.errorMessage, ToastKind::Error);
        } else {
            handleRemoveRequest(parsed.value);
        }
    }

    ImGui::Checkbox("Animar lote nodo a nodo", &animateBatchGrowth_);

    const float halfW = (availW - 6.0f) * 0.5f;
    if (styledButton("+ 1 Aleatorio", ButtonVariant::Secondary, colors, ImVec2(halfW, 30.0f))) {
        handleInsertOneRandom();
    }
    ImGui::SameLine(0.0f, 6.0f);
    char newRandLabel[32];
    std::snprintf(newRandLabel, sizeof(newRandLabel), "Nuevo (%d)", randomCount_);
    if (styledButton(newRandLabel, ButtonVariant::Secondary, colors, ImVec2(halfW, 30.0f))) {
        const DynamicArray<int> keys =
            generateUniqueRandomKeys(static_cast<std::size_t>(randomCount_), 1, 999);
        SavedTreeData data;
        data.mode = tree_.mode();
        data.keys = keys;
        selectedPresetIndex_ = -1;
        loadTreeData(data,
                     "Árbol aleatorio generado con " + std::to_string(keys.size()) + " nodos.");
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (fonts_.monoSmall != nullptr) {
        ImGui::PushFont(fonts_.monoSmall);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
    ImGui::TextUnformatted("Preajustes académicos");
    ImGui::PopStyleColor();
    if (fonts_.monoSmall != nullptr) {
        ImGui::PopFont();
    }

    for (std::size_t i = 0; i < presets_.size(); ++i) {
        const bool isActive = (static_cast<int>(i) == selectedPresetIndex_);
        const char* chipLabel = shortPresetLabel(i, presets_[i].name);

        if (isActive) {
            ImGui::PushStyleColor(ImGuiCol_Border, colors.accentPrimary);
            ImGui::PushStyleColor(ImGuiCol_Text, colors.accentBright);
        }
        const bool clicked =
            styledButton(chipLabel, ButtonVariant::Secondary, colors, ImVec2(halfW, 30.0f));
        if (isActive) {
            ImGui::PopStyleColor(2);
        }

        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", presets_[i].description.c_str());
        }
        if (clicked) {
            selectedPresetIndex_ = static_cast<int>(i);
            SavedTreeData data;
            data.mode = presets_[i].recommendedMode;
            data.keys = presets_[i].keys;
            loadTreeData(data, "Ejemplo cargado: " + presets_[i].name);
            canvas_.centerView(canvasSize);
        }

        if ((i % 2U) == 0U && i + 1U < presets_.size()) {
            ImGui::SameLine(0.0f, 6.0f);
        }
    }
}

void WindowManager::renderExploreTab(const ThemeColors& colors) {
    if (fonts_.monoSmall != nullptr) {
        ImGui::PushFont(fonts_.monoSmall);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
    ImGui::TextUnformatted("Recorridos sistemáticos");
    ImGui::PopStyleColor();
    if (fonts_.monoSmall != nullptr) {
        ImGui::PopFont();
    }

    if (styledButton(
            "Pre-orden   (Raíz -> Izq -> Der)", ButtonVariant::Secondary, colors, ImVec2(-1.0f, 30.0f))) {
        canvas_.clearHighlights();
        const OperationResult<DynamicArray<int>> res = traversePreOrder(tree_.root());
        if (!res.ok) {
            setStatus(res.errorMessage, ToastKind::Error);
        } else {
            animation_.loadTrace("Pre-orden", res.trace, true);
            setStatus("Pre-orden: " + formatIntArray(res.value), ToastKind::Success);
        }
    }
    if (styledButton(
            "In-orden    (Izq -> Raíz -> Der)", ButtonVariant::Secondary, colors, ImVec2(-1.0f, 30.0f))) {
        canvas_.clearHighlights();
        const OperationResult<DynamicArray<int>> res = traverseInOrder(tree_.root());
        if (!res.ok) {
            setStatus(res.errorMessage, ToastKind::Error);
        } else {
            animation_.loadTrace("In-orden", res.trace, true);
            setStatus("In-orden: " + formatIntArray(res.value), ToastKind::Success);
        }
    }
    if (styledButton(
            "Post-orden  (Izq -> Der -> Raíz)", ButtonVariant::Secondary, colors, ImVec2(-1.0f, 30.0f))) {
        canvas_.clearHighlights();
        const OperationResult<DynamicArray<int>> res = traversePostOrder(tree_.root());
        if (!res.ok) {
            setStatus(res.errorMessage, ToastKind::Error);
        } else {
            animation_.loadTrace("Post-orden", res.trace, true);
            setStatus("Post-orden: " + formatIntArray(res.value), ToastKind::Success);
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (fonts_.monoSmall != nullptr) {
        ImGui::PushFont(fonts_.monoSmall);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
    ImGui::TextUnformatted("Búsquedas en árbol y grafo");
    ImGui::PopStyleColor();
    if (fonts_.monoSmall != nullptr) {
        ImGui::PopFont();
    }

    ImGui::SetNextItemWidth(-1.0f);
    if (fonts_.monoBold != nullptr) {
        ImGui::PushFont(fonts_.monoBold);
    }
    ImGui::InputTextWithHint(
        "##SearchInput", "Clave (vacío = recorrer todo)", searchBuffer_, sizeof(searchBuffer_));
    if (fonts_.monoBold != nullptr) {
        ImGui::PopFont();
    }

    if (styledButton("Búsqueda Binaria  ·  ABB", ButtonVariant::Primary, colors, ImVec2(-1.0f, 30.0f))) {
        const OperationResult<int> parsed = parseSingleInteger(searchBuffer_);
        if (!parsed.ok) {
            setStatus(parsed.errorMessage, ToastKind::Error);
        } else {
            handleSearchBinary(parsed.value);
        }
    }

    if (styledButton("Anchura (BFS)  ·  Cola FIFO", ButtonVariant::Secondary, colors, ImVec2(-1.0f, 30.0f))) {
        const bool hasText = (searchBuffer_[0] != '\0');
        if (hasText) {
            const OperationResult<int> parsed = parseSingleInteger(searchBuffer_);
            if (!parsed.ok) {
                setStatus(parsed.errorMessage, ToastKind::Error);
            } else {
                handleSearchBfs(true, parsed.value);
            }
        } else {
            handleSearchBfs(false, 0);
        }
    }

    if (styledButton("Profundidad (DFS)  ·  Pila LIFO", ButtonVariant::Secondary, colors, ImVec2(-1.0f, 30.0f))) {
        const bool hasText = (searchBuffer_[0] != '\0');
        if (hasText) {
            const OperationResult<int> parsed = parseSingleInteger(searchBuffer_);
            if (!parsed.ok) {
                setStatus(parsed.errorMessage, ToastKind::Error);
            } else {
                handleSearchDfs(true, parsed.value);
            }
        } else {
            handleSearchDfs(false, 0);
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (fonts_.monoSmall != nullptr) {
        ImGui::PushFont(fonts_.monoSmall);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
    ImGui::TextUnformatted("Ruta y Ancestro Común (LCA)");
    ImGui::PopStyleColor();
    if (fonts_.monoSmall != nullptr) {
        ImGui::PopFont();
    }

    const float halfW = (ImGui::GetContentRegionAvail().x - 6.0f) * 0.5f;
    ImGui::SetNextItemWidth(halfW);
    ImGui::InputTextWithHint("##LcaA", "Nodo A", lcaBufferA_, sizeof(lcaBufferA_));
    ImGui::SameLine(0.0f, 6.0f);
    ImGui::SetNextItemWidth(halfW);
    ImGui::InputTextWithHint("##LcaB", "Nodo B", lcaBufferB_, sizeof(lcaBufferB_));

    if (styledButton("Calcular LCA y ruta", ButtonVariant::Secondary, colors, ImVec2(-1.0f, 30.0f))) {
        const OperationResult<int> parsedA = parseSingleInteger(lcaBufferA_);
        if (!parsedA.ok) {
            setStatus("Nodo A inválido: " + parsedA.errorMessage, ToastKind::Error);
        } else {
            const OperationResult<int> parsedB = parseSingleInteger(lcaBufferB_);
            if (!parsedB.ok) {
                setStatus("Nodo B inválido: " + parsedB.errorMessage, ToastKind::Error);
            } else {
                handleLcaRequest(parsedA.value, parsedB.value);
            }
        }
    }
}

void WindowManager::renderFileTab(const ThemeColors& colors) {
    if (fonts_.monoSmall != nullptr) {
        ImGui::PushFont(fonts_.monoSmall);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
    ImGui::TextUnformatted("Archivo del proyecto (.arboris)");
    ImGui::PopStyleColor();
    if (fonts_.monoSmall != nullptr) {
        ImGui::PopFont();
    }

    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint(
        "##FilePath", "Archivo .arboris", filePathBuffer_, sizeof(filePathBuffer_));

    const float halfW = (ImGui::GetContentRegionAvail().x - 6.0f) * 0.5f;
    if (styledButton("Guardar", ButtonVariant::Primary, colors, ImVec2(halfW, 30.0f))) {
        FileTreeRepository repo;
        const SavedTreeData data = FileTreeRepository::extractFromTree(tree_);
        const OperationResult<bool> res = repo.save(filePathBuffer_, data);
        if (!res.ok) {
            setStatus(res.errorMessage, ToastKind::Error);
        } else {
            setStatus("Árbol guardado en '" + std::string(filePathBuffer_) + "'.", ToastKind::Success);
        }
    }
    ImGui::SameLine(0.0f, 6.0f);
    if (styledButton("Cargar", ButtonVariant::Secondary, colors, ImVec2(halfW, 30.0f))) {
        FileTreeRepository repo;
        const OperationResult<SavedTreeData> res = repo.load(filePathBuffer_);
        if (!res.ok) {
            setStatus(res.errorMessage, ToastKind::Error);
        } else {
            selectedPresetIndex_ = -1;
            loadTreeData(res.value,
                         "Árbol cargado desde '" + std::string(filePathBuffer_) + "'.");
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (fonts_.monoSmall != nullptr) {
        ImGui::PushFont(fonts_.monoSmall);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
    ImGui::TextUnformatted("Exportar gráfico vectorial (.svg)");
    ImGui::PopStyleColor();
    if (fonts_.monoSmall != nullptr) {
        ImGui::PopFont();
    }

    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint("##SvgPath", "arbol.svg", svgPathBuffer_, sizeof(svgPathBuffer_));
    if (styledButton("Exportar a SVG", ButtonVariant::Secondary, colors, ImVec2(-1.0f, 30.0f))) {
        const OperationResult<bool> svgRes =
            exportTreeToSvg(svgPathBuffer_, tree_, theme_ == ThemeKind::Dark);
        if (!svgRes.ok) {
            setStatus(svgRes.errorMessage, ToastKind::Error);
        } else {
            setStatus("SVG exportado en '" + std::string(svgPathBuffer_) + "'.", ToastKind::Success);
        }
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (fonts_.monoSmall != nullptr) {
        ImGui::PushFont(fonts_.monoSmall);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
    ImGui::TextUnformatted("Métricas estructurales");
    ImGui::PopStyleColor();

    const TreeMetrics& m = cachedTreeMetrics_;
    ImGui::Text("Hojas: %zu  |  Internos: %zu", m.leafCount, m.internalNodeCount);
    ImGui::Text("Altura real: %d  |  Mínima teórica: %d", m.height, m.minTheoreticalHeight);
    ImGui::Text("Lleno: %s  |  Completo: %s",
                m.isFull ? "Sí" : "No",
                m.isComplete ? "Sí" : "No");
    ImGui::Text("Degenerado: %s", m.isDegenerate ? "Sí" : "No");

    ImGui::Spacing();
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::SliderInt("##RandomSliderTab", &randomCount_, 1, 50, "Aleatorio N=%d");
    if (fonts_.monoSmall != nullptr) {
        ImGui::PopFont();
    }
}

void WindowManager::renderCanvasZone(float width, float height, const ImVec2& pos) {
    const ThemeColors colors = getThemeColors(theme_);
    const ImGuiWindowFlags fixedFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                        ImGuiWindowFlags_NoScrollbar;
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(ImVec2(width, height));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("##CanvasPanel", nullptr, fixedFlags);
    ImGui::PopStyleVar();

    const ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    const ImVec2 canvasSize = ImGui::GetContentRegionAvail();

    if (compareMode_) {
        const float halfW = canvasSize.x * 0.5f;
        const ImVec2 leftPos = canvasPos;
        const ImVec2 leftSize(halfW - 1.0f, canvasSize.y);
        const ImVec2 rightPos(canvasPos.x + halfW + 1.0f, canvasPos.y);
        const ImVec2 rightSize(halfW - 1.0f, canvasSize.y);

        compareCanvas_.render(
            shadowBst_, animation_, colors, fonts_, leftPos, leftSize, "##CompareBstCanvas");
        canvas_.render(tree_, animation_, colors, fonts_, rightPos, rightSize, "##CompareAvlCanvas");

        ImDrawList* drawList = ImGui::GetWindowDrawList();
        drawList->AddLine(ImVec2(canvasPos.x + halfW, canvasPos.y),
                          ImVec2(canvasPos.x + halfW, canvasPos.y + canvasSize.y),
                          colors.borderSubtle,
                          2.0f);

        const TreeMetrics& bstM = cachedShadowMetrics_;
        const TreeMetrics& avlM = cachedTreeMetrics_;
        if (fonts_.monoSmall != nullptr) {
            ImGui::PushFont(fonts_.monoSmall);
        }
        char leftBadge[96];
        std::snprintf(leftBadge,
                      sizeof(leftBadge),
                      "ABB Sin balancear · Altura %d · %s",
                      bstM.height,
                      bstM.isBalanced ? "Equilibrado" : "Desequilibrado");
        drawList->AddRectFilled(
            ImVec2(leftPos.x + 14.0f, leftPos.y + 12.0f),
            ImVec2(leftPos.x + 14.0f + ImGui::CalcTextSize(leftBadge).x + 20.0f, leftPos.y + 38.0f),
            colors.hudBg,
            7.0f);
        drawList->AddText(ImVec2(leftPos.x + 24.0f, leftPos.y + 18.0f),
                          bstM.isBalanced ? colors.textPrimary : colors.stateImbalanced,
                          leftBadge);

        char rightBadge[96];
        std::snprintf(rightBadge,
                      sizeof(rightBadge),
                      "AVL Autobalanceado · Altura %d",
                      avlM.height);
        drawList->AddRectFilled(
            ImVec2(rightPos.x + 14.0f, rightPos.y + 12.0f),
            ImVec2(rightPos.x + 14.0f + ImGui::CalcTextSize(rightBadge).x + 20.0f, rightPos.y + 38.0f),
            colors.hudBg,
            7.0f);
        drawList->AddText(
            ImVec2(rightPos.x + 24.0f, rightPos.y + 18.0f), colors.accentBright, rightBadge);
        if (fonts_.monoSmall != nullptr) {
            ImGui::PopFont();
        }
    } else {
        canvas_.render(tree_, animation_, colors, fonts_, canvasPos, canvasSize);
    }

    int rightClickedKey = 0;
    if (canvas_.consumeRightClickedNode(rightClickedKey)) {
        contextMenuKey_ = rightClickedKey;
        openNodeContextMenu_ = true;
    }

    if (openNodeContextMenu_) {
        ImGui::OpenPopup("##NodeContextMenu");
        openNodeContextMenu_ = false;
    }
    if (ImGui::BeginPopup("##NodeContextMenu")) {
        ImGui::Text("Nodo %d", contextMenuKey_);
        ImGui::Separator();
        if (ImGui::MenuItem("Camino desde la raíz")) {
            const OperationResult<PathOutcome> pathRes = tree_.findPathFromRoot(contextMenuKey_);
            if (pathRes.ok && pathRes.value.found) {
                canvas_.setHighlightedPath(pathRes.value.pathKeys, 0, false);
                animation_.loadTrace("Ruta desde raíz", pathRes.trace, true);
                setStatus("Ruta hacia " + std::to_string(contextMenuKey_) + " (" +
                              std::to_string(pathRes.value.distance) + " aristas).",
                          ToastKind::Success);
            } else {
                setStatus(pathRes.errorMessage, ToastKind::Error);
            }
        }
        if (ImGui::MenuItem("Resaltar subárbol")) {
            const DynamicArray<int> subKeys = tree_.collectSubtreeKeys(contextMenuKey_);
            canvas_.setHighlightedSubtree(subKeys);
            setStatus("Subárbol de " + std::to_string(contextMenuKey_) + " (" +
                          std::to_string(subKeys.size()) + " nodos).",
                      ToastKind::Info);
        }
        if (ImGui::MenuItem("Métricas del subárbol")) {
            TreeMetrics subM;
            if (tree_.getSubtreeMetrics(contextMenuKey_, subM)) {
                setStatus("Subárbol " + std::to_string(contextMenuKey_) + ": " +
                              std::to_string(subM.nodeCount) + " nodos · " +
                              std::to_string(subM.leafCount) + " hojas · Altura " +
                              std::to_string(subM.height),
                          ToastKind::Info);
            }
        }
        if (ImGui::MenuItem("Limpiar resaltados")) {
            canvas_.clearHighlights();
            setStatus("Resaltados limpiados.", ToastKind::Info);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Eliminar nodo")) {
            handleRemoveRequest(contextMenuKey_);
        }
        ImGui::EndPopup();
    }

    if (tree_.isEmpty() && pendingBatchKeys_.isEmpty()) {
        const float cardW = 376.0f;
        const float cardH = 186.0f;
        ImGui::SetCursorScreenPos(ImVec2(canvasPos.x + (canvasSize.x - cardW) * 0.5f,
                                         canvasPos.y + (canvasSize.y - cardH) * 0.5f));
        ImGui::PushStyleColor(ImGuiCol_ChildBg, colors.hudBg);
        ImGui::PushStyleColor(ImGuiCol_Border, colors.borderSubtle);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(20.0f, 18.0f));
        if (ImGui::BeginChild("##EmptyCanvasCard",
                              ImVec2(cardW, cardH),
                              ImGuiChildFlags_Borders,
                              ImGuiWindowFlags_NoScrollbar)) {
            const ImVec2 bPos = ImGui::GetCursorScreenPos();
            drawBrandBadge(ImGui::GetWindowDrawList(), bPos, 32.0f, colors);
            ImGui::Dummy(ImVec2(32.0f, 32.0f));
            ImGui::SameLine(0.0f, 12.0f);
            if (fonts_.bold != nullptr) {
                ImGui::PushFont(fonts_.bold);
            }
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted("Estudio de Árboles Binarios");
            if (fonts_.bold != nullptr) {
                ImGui::PopFont();
            }

            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
            ImGui::TextWrapped(
                "Inserta claves, usa Ctrl+K para comandos rápidos o inicia con una escena:");
            ImGui::PopStyleColor();
            ImGui::Spacing();

            const float thirdW = (ImGui::GetContentRegionAvail().x - 12.0f) / 3.0f;
            if (styledButton("Árbol 7", ButtonVariant::Primary, colors, ImVec2(thirdW, 32.0f))) {
                if (!presets_.isEmpty()) {
                    selectedPresetIndex_ = 0;
                    SavedTreeData data;
                    data.mode = presets_[0].recommendedMode;
                    data.keys = presets_[0].keys;
                    loadTreeData(data, "Ejemplo cargado: " + presets_[0].name);
                }
            }
            ImGui::SameLine(0.0f, 6.0f);
            if (styledButton("Rotación LR", ButtonVariant::Secondary, colors, ImVec2(thirdW, 32.0f))) {
                if (presets_.size() > 4U) {
                    selectedPresetIndex_ = 4;
                    SavedTreeData data;
                    data.mode = presets_[4].recommendedMode;
                    data.keys = presets_[4].keys;
                    loadTreeData(data, "Ejemplo cargado: " + presets_[4].name);
                }
            }
            ImGui::SameLine(0.0f, 6.0f);
            if (styledButton("Aleatorio", ButtonVariant::Secondary, colors, ImVec2(thirdW, 32.0f))) {
                const DynamicArray<int> keys =
                    generateUniqueRandomKeys(static_cast<std::size_t>(randomCount_), 1, 999);
                SavedTreeData data;
                data.mode = tree_.mode();
                data.keys = keys;
                selectedPresetIndex_ = -1;
                loadTreeData(data,
                             "Árbol aleatorio generado con " + std::to_string(keys.size()) +
                                 " nodos.");
            }
        }
        ImGui::EndChild();
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(2);
    }

    if (!compareMode_) {
        const TreeMetrics& metrics = cachedTreeMetrics_;
        if (fonts_.monoSmall != nullptr) {
            ImGui::PushFont(fonts_.monoSmall);
        }
        char stripText[128];
        if (metrics.hasKeys) {
            std::snprintf(stripText,
                          sizeof(stripText),
                          "%zu nodos  ·  Altura %d  ·  Hojas %zu  ·  %s",
                          metrics.nodeCount,
                          metrics.height,
                          metrics.leafCount,
                          metrics.isBalanced ? "Balanceado" : "Desequilibrado");
        } else {
            std::snprintf(stripText, sizeof(stripText), "0 nodos  ·  Altura 0  ·  Vacío");
        }
        const ImVec2 stripTxtSz = ImGui::CalcTextSize(stripText);
        const float stripW = stripTxtSz.x + 36.0f;
        const float stripH = 30.0f;
        const ImVec2 stripPos(canvasPos.x + 16.0f, canvasPos.y + 14.0f);
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        const ImU32 dotColor = !metrics.hasKeys
                                   ? colors.nodeBorder
                                   : (metrics.isBalanced ? colors.stateFound : colors.stateImbalanced);
        drawList->AddRectFilled(
            stripPos, ImVec2(stripPos.x + stripW, stripPos.y + stripH), colors.hudBg, 8.0f);
        drawList->AddRect(stripPos,
                          ImVec2(stripPos.x + stripW, stripPos.y + stripH),
                          colors.borderSubtle,
                          8.0f,
                          0,
                          1.0f);
        drawList->AddCircleFilled(
            ImVec2(stripPos.x + 14.0f, stripPos.y + stripH * 0.5f), 3.6f, dotColor);
        drawList->AddText(
            ImVec2(stripPos.x + 24.0f, stripPos.y + (stripH - stripTxtSz.y) * 0.5f),
            colors.textPrimary,
            stripText);
        if (fonts_.monoSmall != nullptr) {
            ImGui::PopFont();
        }
    }

    renderToastOverlay(toast_, canvasPos, canvasSize, colors, fonts_);

    if (canvas_.hasSelectedKey()) {
        SnapshotNode info;
        if (tree_.findNodeInfo(canvas_.selectedKey(), info)) {
            const std::string pStr = info.hasParent ? std::to_string(info.parentKey) : "-";
            const std::string lStr = info.hasLeft ? std::to_string(info.leftKey) : "-";
            const std::string rStr = info.hasRight ? std::to_string(info.rightKey) : "-";

            char inspectText[128];
            std::snprintf(inspectText,
                          sizeof(inspectText),
                          "Nodo %d  ·  h:%d  ·  FE:%d  ·  Padre %s  ·  Izq %s  ·  Der %s",
                          info.key,
                          info.height,
                          info.balanceFactor,
                          pStr.c_str(),
                          lStr.c_str(),
                          rStr.c_str());

            if (fonts_.monoSmall != nullptr) {
                ImGui::PushFont(fonts_.monoSmall);
            }
            const ImVec2 inspSz = ImGui::CalcTextSize(inspectText);
            if (fonts_.monoSmall != nullptr) {
                ImGui::PopFont();
            }

            const float hudW = inspSz.x + 62.0f;
            const float hudH = 36.0f;
            const ImVec2 hudPos(canvasPos.x + 16.0f, canvasPos.y + canvasSize.y - hudH - 14.0f);
            ImGui::SetCursorScreenPos(hudPos);
            ImGui::PushStyleColor(ImGuiCol_ChildBg, colors.hudBg);
            ImGui::PushStyleColor(ImGuiCol_Border, colors.borderSubtle);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 5.0f));
            if (ImGui::BeginChild("##InspectHud",
                                  ImVec2(hudW, hudH),
                                  ImGuiChildFlags_Borders,
                                  ImGuiWindowFlags_NoScrollbar)) {
                if (fonts_.monoSmall != nullptr) {
                    ImGui::PushFont(fonts_.monoSmall);
                }
                ImGui::AlignTextToFramePadding();
                ImGui::TextUnformatted(inspectText);
                if (fonts_.monoSmall != nullptr) {
                    ImGui::PopFont();
                }
                ImGui::SameLine(0.0f, 10.0f);
                if (iconButton("##InspectDeleteBtn",
                               IconKind::Trash,
                               ButtonVariant::Ghost,
                               colors,
                               ImVec2(24.0f, 24.0f),
                               "Eliminar nodo seleccionado")) {
                    handleRemoveRequest(info.key);
                }
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::PopStyleColor(2);
        }
    }

    const float camHudW = 198.0f;
    const float camHudH = 36.0f;
    ImGui::SetCursorScreenPos(ImVec2(canvasPos.x + canvasSize.x - camHudW - 16.0f,
                                     canvasPos.y + canvasSize.y - camHudH - 14.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, colors.hudBg);
    ImGui::PushStyleColor(ImGuiCol_Border, colors.borderSubtle);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6.0f, 5.0f));
    if (ImGui::BeginChild("##CameraHud",
                          ImVec2(camHudW, camHudH),
                          ImGuiChildFlags_Borders,
                          ImGuiWindowFlags_NoScrollbar)) {
        if (iconButton("##ZoomOutBtn",
                       IconKind::Minus,
                       ButtonVariant::Ghost,
                       colors,
                       ImVec2(24.0f, 24.0f),
                       "Alejar")) {
            canvas_.zoomOut(canvasSize);
        }
        ImGui::SameLine(0.0f, 4.0f);
        if (fonts_.monoSmall != nullptr) {
            ImGui::PushFont(fonts_.monoSmall);
        }
        ImGui::AlignTextToFramePadding();
        ImGui::Text("%3d%%", canvas_.zoomPercent());
        if (fonts_.monoSmall != nullptr) {
            ImGui::PopFont();
        }
        ImGui::SameLine(0.0f, 4.0f);
        if (iconButton("##ZoomInBtn",
                       IconKind::Plus,
                       ButtonVariant::Ghost,
                       colors,
                       ImVec2(24.0f, 24.0f),
                       "Acercar")) {
            canvas_.zoomIn(canvasSize);
        }
        ImGui::SameLine(0.0f, 6.0f);
        if (styledButton("Centrar", ButtonVariant::Ghost, colors, ImVec2(76.0f, 24.0f))) {
            canvas_.centerView(canvasSize);
            if (compareMode_) {
                compareCanvas_.centerView(ImVec2(canvasSize.x * 0.5f, canvasSize.y));
            }
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);

    ImGui::End();
}

void WindowManager::renderPseudocodeDrawer(float width, float height, const ImVec2& pos) {
    const ThemeColors colors = getThemeColors(theme_);
    const ImGuiWindowFlags fixedFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse;
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(ImVec2(width, height));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 14.0f));
    ImGui::Begin("##PseudocodeDrawer", nullptr, fixedFlags);
    ImGui::PopStyleVar();

    const PseudocodeView view =
        buildPseudocodeForStep(animation_.operationTitle(), animation_.currentStep());

    if (fonts_.bold != nullptr) {
        ImGui::PushFont(fonts_.bold);
    }
    ImGui::TextUnformatted(view.title.c_str());
    if (fonts_.bold != nullptr) {
        ImGui::PopFont();
    }

    if (fonts_.monoSmall != nullptr) {
        ImGui::PushFont(fonts_.monoSmall);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, colors.accentBright);
    ImGui::TextUnformatted(view.complexity.c_str());
    ImGui::PopStyleColor();
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 2.0f));
    for (std::size_t i = 0; i < view.lines.size(); ++i) {
        const bool isActive = (static_cast<int>(i) == view.activeLine);
        const ImVec2 linePos = ImGui::GetCursorScreenPos();
        const float lineH = 26.0f;
        const float rawW = ImGui::GetContentRegionAvail().x;
        const float lineW = (rawW > 1.0f) ? rawW : 1.0f;
        if (isActive) {
            drawList->AddRectFilled(linePos,
                                    ImVec2(linePos.x + lineW, linePos.y + lineH),
                                    colors.surfaceElevated,
                                    5.0f);
            drawList->AddRectFilled(
                linePos, ImVec2(linePos.x + 3.0f, linePos.y + lineH), colors.accentPrimary, 2.0f);
        }

        drawList->PushClipRect(
            linePos, ImVec2(linePos.x + lineW, linePos.y + lineH), true);
        drawList->AddText(ImVec2(linePos.x + 10.0f, linePos.y + 5.0f),
                          isActive ? colors.accentBright : colors.textSecondary,
                          view.lines[i].c_str());
        drawList->PopClipRect();
        ImGui::Dummy(ImVec2(lineW, lineH));
    }
    ImGui::PopStyleVar();

    if (fonts_.monoSmall != nullptr) {
        ImGui::PopFont();
    }

    ImGui::End();
}

void WindowManager::renderPlayerBar(float width, float height, const ImVec2& pos) {
    const ThemeColors colors = getThemeColors(theme_);
    const ImGuiWindowFlags fixedFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                        ImGuiWindowFlags_NoScrollbar;
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(ImVec2(width, height));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 12.0f));
    ImGui::Begin("##PlayerBar", nullptr, fixedFlags);
    ImGui::PopStyleVar();

    const float midY = pos.y + height * 0.5f;
    ImGui::SetCursorScreenPos(ImVec2(pos.x + 16.0f, midY - 14.0f));
    if (iconButton(
            "##JumpStartBtn", IconKind::SkipBack, ButtonVariant::Ghost, colors, ImVec2(28.0f, 28.0f), "Inicio")) {
        animation_.jumpToStart();
    }
    ImGui::SameLine(0.0f, 4.0f);
    if (iconButton("##StepBackBtn",
                   IconKind::StepBack,
                   ButtonVariant::Ghost,
                   colors,
                   ImVec2(28.0f, 28.0f),
                   "Paso anterior")) {
        animation_.stepBackward();
    }
    ImGui::SameLine(0.0f, 8.0f);
    ImGui::SetCursorScreenPos(ImVec2(ImGui::GetCursorScreenPos().x, midY - 19.0f));
    if (circularIconButton("##PlayPauseBtn",
                           animation_.isPlaying() ? IconKind::Pause : IconKind::Play,
                           colors,
                           38.0f,
                           animation_.isPlaying() ? "Pausar (Espacio)" : "Reproducir (Espacio)")) {
        animation_.togglePlayPause();
    }
    ImGui::SameLine(0.0f, 8.0f);
    ImGui::SetCursorScreenPos(ImVec2(ImGui::GetCursorScreenPos().x, midY - 14.0f));
    if (iconButton("##StepFwdBtn",
                   IconKind::StepForward,
                   ButtonVariant::Ghost,
                   colors,
                   ImVec2(28.0f, 28.0f),
                   "Paso siguiente")) {
        animation_.stepForward();
    }
    ImGui::SameLine(0.0f, 4.0f);
    if (iconButton("##JumpEndBtn",
                   IconKind::SkipForward,
                   ButtonVariant::Ghost,
                   colors,
                   ImVec2(28.0f, 28.0f),
                   "Completar lote / Ir al final")) {
        flushPendingBatch();
        animation_.jumpToEnd();
    }

    ImGui::SameLine(0.0f, 16.0f);
    ImGui::SetCursorScreenPos(ImVec2(ImGui::GetCursorScreenPos().x, midY - 15.0f));
    const char* speedLabels[] = {"0.5x", "1x", "2x", "4x"};
    const float speedValues[] = {0.5f, 1.0f, 2.0f, 4.0f};
    float speed = animation_.speed();
    if (speedPillSelector("##SpeedPills", speedLabels, speedValues, 4, speed, colors, fonts_)) {
        animation_.setSpeed(speed);
    }

    const float centerStartX = pos.x + 390.0f;
    const float rightAreaW = 350.0f;
    const float centerW = (pos.x + width - rightAreaW - centerStartX > 180.0f)
                              ? (pos.x + width - rightAreaW - centerStartX)
                              : 180.0f;

    const AnimationStep* step = animation_.currentStep();
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    if (step != nullptr) {
        if (fonts_.monoSmall != nullptr) {
            ImGui::PushFont(fonts_.monoSmall);
        }
        char stepLabel[32];
        std::snprintf(stepLabel,
                      sizeof(stepLabel),
                      "Paso %zu / %zu",
                      animation_.currentStepIndex() + 1,
                      animation_.totalSteps());
        const ImVec2 stepSz = ImGui::CalcTextSize(stepLabel);
        if (fonts_.monoSmall != nullptr) {
            ImGui::PopFont();
        }

        const ImU32 msgCol =
            (step->kind == StepKind::NotFound) ? colors.stateImbalanced : colors.textPrimary;
        drawList->PushClipRect(ImVec2(centerStartX, pos.y + 14.0f),
                               ImVec2(centerStartX + centerW - stepSz.x - 12.0f, pos.y + 42.0f),
                               true);
        drawList->AddText(ImVec2(centerStartX, pos.y + 18.0f), msgCol, step->message.c_str());
        drawList->PopClipRect();

        if (fonts_.monoSmall != nullptr) {
            ImGui::PushFont(fonts_.monoSmall);
        }
        drawList->AddText(ImVec2(centerStartX + centerW - stepSz.x, pos.y + 19.0f),
                          colors.textSecondary,
                          stepLabel);
        if (fonts_.monoSmall != nullptr) {
            ImGui::PopFont();
        }

        const float barY = pos.y + 46.0f;
        const float barH = 6.0f;
        const float frac = (animation_.totalSteps() > 0)
                               ? (static_cast<float>(animation_.currentStepIndex() + 1) /
                                  static_cast<float>(animation_.totalSteps()))
                               : 0.0f;
        drawList->AddRectFilled(ImVec2(centerStartX, barY),
                                ImVec2(centerStartX + centerW, barY + barH),
                                colors.surfaceSunken,
                                99.0f);
        drawList->AddRect(ImVec2(centerStartX, barY),
                          ImVec2(centerStartX + centerW, barY + barH),
                          colors.borderSubtle,
                          99.0f,
                          0,
                          1.0f);
        if (frac > 0.0f) {
            const ImU32 barCol =
                (step->kind == StepKind::NotFound) ? colors.stateImbalanced : colors.accentPrimary;
            drawList->AddRectFilled(ImVec2(centerStartX, barY),
                                    ImVec2(centerStartX + centerW * frac, barY + barH),
                                    barCol,
                                    99.0f);
        }

        const float rightStartX = centerStartX + centerW + 24.0f;
        ImGui::SetCursorScreenPos(ImVec2(rightStartX, pos.y + 14.0f));
        drawValueChips("Salida", step->visitedSequence, colors.textPrimary, false, colors, fonts_, 6);

        ImGui::SetCursorScreenPos(ImVec2(rightStartX, pos.y + 45.0f));
        drawValueChips("Cola / Pila", step->frontier, colors.stateFrontier, true, colors, fonts_, 6);
    } else {
        ImGui::SetCursorScreenPos(ImVec2(centerStartX, midY - 8.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
        ImGui::TextUnformatted(
            "Sin traza activa  ·  [Ctrl+K] Comandos  ·  [Ctrl+Z/Y] Deshacer/Rehacer  ·  [Espacio] Play");
        ImGui::PopStyleColor();
    }

    ImGui::End();
}

void WindowManager::renderModals(const ImVec2& canvasSize) {
    const ThemeColors colors = getThemeColors(theme_);

    if (openCommandPalette_) {
        ImGui::OpenPopup("Paleta de comandos (Ctrl+K)");
        openCommandPalette_ = false;
    }
    if (ImGui::BeginPopupModal(
            "Paleta de comandos (Ctrl+K)", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (focusCommandInput_) {
            ImGui::SetKeyboardFocusHere();
            focusCommandInput_ = false;
        }
        ImGui::SetNextItemWidth(420.0f);
        const bool submitted = ImGui::InputTextWithHint("##CmdInput",
                                                        "Ej: ins 40, 20 | del 25 | bfs 30 | lca 10 30 | svg",
                                                        commandPaletteBuffer_,
                                                        sizeof(commandPaletteBuffer_),
                                                        ImGuiInputTextFlags_EnterReturnsTrue);
        if (submitted) {
            const std::string cmd = commandPaletteBuffer_;
            commandPaletteBuffer_[0] = '\0';
            ImGui::CloseCurrentPopup();
            executeQuickCommand(cmd);
        }

        ImGui::Spacing();
        if (fonts_.monoSmall != nullptr) {
            ImGui::PushFont(fonts_.monoSmall);
        }
        ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
        ImGui::TextUnformatted("Comandos: ins <claves> · del <k> · buscar <k> · bfs [k] · dfs [k]");
        ImGui::TextUnformatted("          lca <a> <b> · preorden · inorden · postorden · comparar");
        ImGui::TextUnformatted("          deshacer · rehacer · svg [ruta] · aleatorio [n] · limpiar");
        ImGui::PopStyleColor();
        if (fonts_.monoSmall != nullptr) {
            ImGui::PopFont();
        }
        ImGui::Spacing();
        if (styledButton("Cerrar (Esc)", ButtonVariant::Ghost, colors, ImVec2(420.0f, 28.0f)) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    if (openTwoChildModal_) {
        ImGui::OpenPopup("Elegir reemplazo (nodo con dos hijos)");
        openTwoChildModal_ = false;
    }
    if (ImGui::BeginPopupModal("Elegir reemplazo (nodo con dos hijos)",
                               nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("El nodo %d tiene dos hijos.", pendingDeleteKey_);
        ImGui::Text("Selecciona la estrategia de reemplazo que preserva el orden del ABB:");
        ImGui::Spacing();

        char succLabel[96];
        std::snprintf(succLabel,
                      sizeof(succLabel),
                      "Menor de los mayores (Sucesor in-orden: %d)",
                      pendingSuccessor_);
        if (styledButton(succLabel, ButtonVariant::Primary, colors, ImVec2(370.0f, 32.0f))) {
            executeRemoveWithStrategy(pendingDeleteKey_,
                                      TwoChildDeletionStrategy::InOrderSuccessor);
            ImGui::CloseCurrentPopup();
        }

        char predLabel[96];
        std::snprintf(predLabel,
                      sizeof(predLabel),
                      "Mayor de los menores (Predecesor in-orden: %d)",
                      pendingPredecessor_);
        if (styledButton(predLabel, ButtonVariant::Secondary, colors, ImVec2(370.0f, 32.0f))) {
            executeRemoveWithStrategy(pendingDeleteKey_,
                                      TwoChildDeletionStrategy::InOrderPredecessor);
            ImGui::CloseCurrentPopup();
        }

        if (styledButton("Cancelar", ButtonVariant::Ghost, colors, ImVec2(370.0f, 30.0f))) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    if (openAvlConfirmModal_) {
        ImGui::OpenPopup("Balancear al cambiar a modo AVL");
        openAvlConfirmModal_ = false;
    }
    if (ImGui::BeginPopupModal("Balancear al cambiar a modo AVL",
                               nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("El árbol actual tiene desequilibrios (|FE| > 1).");
        ImGui::Text("¿Deseas balancearlo automáticamente para activar el modo AVL?");
        ImGui::Spacing();
        if (styledButton(
                "Balancear y activar AVL", ButtonVariant::Primary, colors, ImVec2(210.0f, 32.0f))) {
            history_.recordState(tree_, "Balancear y activar AVL");
            const OperationResult<bool> res = tree_.balanceManually();
            tree_.setMode(TreeMode::AutoAVL);
            refreshTreeMetrics();
            animation_.loadTrace("Balanceo al activar AVL", res.trace, true);
            canvas_.syncLayout(tree_.root(), animation_.speed());
            canvas_.centerView(canvasSize);
            setStatus("Árbol balanceado y modo AVL activado.", ToastKind::Success);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (styledButton("Cancelar", ButtonVariant::Secondary, colors, ImVec2(120.0f, 32.0f))) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    if (openHelpModal_) {
        ImGui::OpenPopup("Ayuda — Arboris");
        openHelpModal_ = false;
    }
    if (ImGui::BeginPopupModal("Ayuda — Arboris", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        const ImVec2 badgePos = ImGui::GetCursorScreenPos();
        drawBrandBadge(ImGui::GetWindowDrawList(), badgePos, 36.0f, colors);
        ImGui::Dummy(ImVec2(36.0f, 36.0f));
        ImGui::SameLine(0.0f, 12.0f);
        if (fonts_.bold != nullptr) {
            ImGui::PushFont(fonts_.bold);
        }
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Arboris v2.0.0 — Estudio de Árboles Binarios");
        if (fonts_.bold != nullptr) {
            ImGui::PopFont();
        }
        ImGui::Separator();
        ImGui::Spacing();
        ImGui::Text("Controles del lienzo y atajos de teclado:");
        ImGui::BulletText("Arrastrar con clic izquierdo/derecho: mover cámara (pan).");
        ImGui::BulletText("Rueda del ratón: zoom centrado en el cursor.");
        ImGui::BulletText("Clic derecho sobre un nodo: menú contextual (camino, subárbol, eliminar).");
        ImGui::BulletText("[Ctrl+K]: Paleta de comandos rápida  |  [Ctrl+Z / Ctrl+Y]: Deshacer / Rehacer.");
        ImGui::BulletText("[Espacio]: Play/Pausa  |  [<- / ->]: Paso  |  [F]: Centrar  |  [Supr]: Eliminar.");
        ImGui::Spacing();
        ImGui::Text("Estados visuales:");
        ImGui::BulletText("Ámbar (brillo + flujo): comparación o visita actual.");
        ImGui::BulletText("Esmeralda (doble anillo + onda): encontrado, insertado o LCA.");
        ImGui::BulletText("Cian (borde discontinuo / ruta): cola BFS, pila DFS o ruta.");
        ImGui::BulletText("Coral: error, clave duplicada, desequilibrio o nodo no encontrado.");
        ImGui::BulletText("Violeta (arco + badge LL/RR/LR/RL): pivote de rotación AVL.");
        ImGui::Spacing();
        if (styledButton("Cerrar", ButtonVariant::Primary, colors, ImVec2(140.0f, 32.0f))) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void WindowManager::handleInsertInput() {
    const OperationResult<DynamicArray<int>> parsed = parseIntegerBatch(inputBuffer_);
    if (!parsed.ok) {
        setStatus(parsed.errorMessage, ToastKind::Error);
        return;
    }
    handleInsertBatchList(parsed.value, "Insertar");
}

void WindowManager::handleInsertBatchList(const DynamicArray<int>& keys, const std::string& label) {
    flushPendingBatch();
    const std::size_t currentCount = cachedTreeMetrics_.nodeCount;
    if (currentCount + keys.size() > kMaxVisualNodes) {
        setStatus("Se alcanzó el límite visual de 250 nodos para mantener la fluidez del lienzo.",
                  ToastKind::Error);
        return;
    }

    history_.recordState(tree_, label);
    canvas_.clearHighlights();

    if (animateBatchGrowth_ && keys.size() > 1U && keys.size() <= 25U) {
        pendingBatchKeys_ = keys;
        pendingBatchIndex_ = 0;
        batchTimer_ = 0.42f;
        setStatus("Insertando " + std::to_string(keys.size()) + " nodos paso a paso...",
                  ToastKind::Info);
        return;
    }

    DynamicArray<AnimationStep> combinedTrace;
    std::size_t insertedCount = 0;
    std::string lastError;
    int duplicateKey = 0;
    bool hadDuplicate = false;

    for (std::size_t i = 0; i < keys.size(); ++i) {
        const OperationResult<bool> res = tree_.insert(keys[i]);
        for (std::size_t j = 0; j < res.trace.size(); ++j) {
            combinedTrace.pushBack(res.trace[j]);
        }
        if (res.ok) {
            insertionOrder_.pushBack(keys[i]);
            ++insertedCount;
        } else {
            lastError = res.errorMessage;
            duplicateKey = keys[i];
            hadDuplicate = true;
        }
    }

    syncShadowBst();
    canvas_.syncLayout(tree_.root(), animation_.speed());
    if (hadDuplicate) {
        canvas_.triggerRipple(duplicateKey, getThemeColors(theme_).stateImbalanced, 0.75f);
    }
    if (!combinedTrace.isEmpty()) {
        animation_.loadTrace("Inserción", combinedTrace, true);
        logDebugTrace("Inserción", combinedTrace);
    }

    if (insertedCount == 0 && !lastError.empty()) {
        setStatus(lastError, ToastKind::Error);
    } else if (!lastError.empty()) {
        setStatus("Se insertaron " + std::to_string(insertedCount) + " nodos. Aviso: " + lastError,
                  ToastKind::Error);
    } else {
        setStatus("Se insertaron " + std::to_string(insertedCount) + " nodo(s) correctamente.",
                  ToastKind::Success);
    }
}

void WindowManager::handleInsertOneRandom() {
    flushPendingBatch();
    if (cachedTreeMetrics_.nodeCount >= kMaxVisualNodes) {
        setStatus("Se alcanzó el límite visual de 250 nodos para mantener la fluidez del lienzo.",
                  ToastKind::Error);
        return;
    }

    for (int attempt = 0; attempt < 20; ++attempt) {
        const DynamicArray<int> candidates = generateUniqueRandomKeys(8U, 1, 999);
        for (std::size_t i = 0; i < candidates.size(); ++i) {
            if (!tree_.contains(candidates[i])) {
                history_.recordState(tree_, "Insertar aleatorio");
                const OperationResult<bool> res = tree_.insert(candidates[i]);
                if (res.ok) {
                    insertionOrder_.pushBack(candidates[i]);
                    syncShadowBst();
                    animation_.loadTrace("Inserción aleatoria", res.trace, true);
                    logDebugTrace("Inserción aleatoria", res.trace);
                    canvas_.syncLayout(tree_.root(), animation_.speed());
                    setStatus("Nodo " + std::to_string(candidates[i]) + " insertado.",
                              ToastKind::Success);
                    return;
                }
            }
        }
    }
    setStatus("No se encontró un valor aleatorio disponible en [1, 999].", ToastKind::Error);
}

void WindowManager::handleRemoveRequest(int key) {
    flushPendingBatch();
    if (tree_.isEmpty()) {
        setStatus("El árbol está vacío. Inserta al menos un nodo para ejecutar esta operación.",
                  ToastKind::Error);
        return;
    }
    if (!tree_.contains(key)) {
        setStatus("No se encontró el valor " + std::to_string(key) +
                      " en el árbol; no se realizaron cambios.",
                  ToastKind::Error);
        return;
    }
    if (tree_.hasTwoChildren(key) &&
        tree_.getTwoChildCandidates(key, pendingPredecessor_, pendingSuccessor_)) {
        pendingDeleteKey_ = key;
        openTwoChildModal_ = true;
        return;
    }
    executeRemoveWithStrategy(key, TwoChildDeletionStrategy::InOrderSuccessor);
}

void WindowManager::executeRemoveWithStrategy(int key, TwoChildDeletionStrategy strategy) {
    history_.recordState(tree_, "Eliminar " + std::to_string(key));
    canvas_.clearHighlights();
    const OperationResult<bool> res = tree_.remove(key, strategy);
    if (!res.ok) {
        setStatus(res.errorMessage, ToastKind::Error);
        return;
    }
    removeKeyFromLog(insertionOrder_, key);
    syncShadowBst();
    animation_.loadTrace("Eliminación", res.trace, true);
    logDebugTrace("Eliminación", res.trace);
    canvas_.syncLayout(tree_.root(), animation_.speed());
    setStatus("Nodo " + std::to_string(key) + " eliminado correctamente.", ToastKind::Success);
}

void WindowManager::handleUndo() {
    flushPendingBatch();
    const OperationResult<std::string> res = history_.undo(tree_);
    if (!res.ok) {
        setStatus(res.errorMessage, ToastKind::Error);
        return;
    }
    insertionOrder_.clear();
    collectPreOrderKeys(tree_.root(), insertionOrder_);
    syncShadowBst();
    animation_.clear();
    canvas_.clearHighlights();
    canvas_.clearSelection();
    canvas_.syncLayout(tree_.root(), animation_.speed());
    setStatus("Deshecho: " + res.value, ToastKind::Info);
}

void WindowManager::handleRedo() {
    flushPendingBatch();
    const OperationResult<std::string> res = history_.redo(tree_);
    if (!res.ok) {
        setStatus(res.errorMessage, ToastKind::Error);
        return;
    }
    insertionOrder_.clear();
    collectPreOrderKeys(tree_.root(), insertionOrder_);
    syncShadowBst();
    animation_.clear();
    canvas_.clearHighlights();
    canvas_.clearSelection();
    canvas_.syncLayout(tree_.root(), animation_.speed());
    setStatus("Rehecho: " + res.value, ToastKind::Info);
}

void WindowManager::handleSearchBinary(int key) {
    canvas_.clearHighlights();
    const OperationResult<SearchOutcome> res = tree_.searchBinary(key);
    if (!res.ok) {
        setStatus(res.errorMessage, ToastKind::Error);
        return;
    }
    animation_.loadTrace("Búsqueda Binaria", res.trace, true);
    logDebugTrace("Búsqueda Binaria", res.trace);
    if (res.value.found) {
        setStatus("Valor " + std::to_string(key) + " encontrado en " +
                      std::to_string(res.value.comparisons) + " comparaciones.",
                  ToastKind::Success);
    } else {
        setStatus(res.errorMessage, ToastKind::Error);
    }
}

void WindowManager::handleSearchBfs(bool hasTarget, int target) {
    canvas_.clearHighlights();
    const OperationResult<SearchOutcome> res = breadthFirstSearch(tree_.root(), hasTarget, target);
    if (!res.ok) {
        setStatus(res.errorMessage, ToastKind::Error);
        return;
    }
    animation_.loadTrace("BFS", res.trace, true);
    logDebugTrace("BFS", res.trace);
    if (hasTarget && !res.value.found) {
        setStatus(res.errorMessage, ToastKind::Error);
    } else if (hasTarget) {
        setStatus("BFS: valor " + std::to_string(target) + " encontrado en " +
                      std::to_string(res.value.comparisons) + " pasos.",
                  ToastKind::Success);
    } else {
        setStatus("BFS completado (" + std::to_string(res.value.visitedOrder.size()) + " nodos).",
                  ToastKind::Success);
    }
}

void WindowManager::handleSearchDfs(bool hasTarget, int target) {
    canvas_.clearHighlights();
    const OperationResult<SearchOutcome> res = depthFirstSearch(tree_.root(), hasTarget, target);
    if (!res.ok) {
        setStatus(res.errorMessage, ToastKind::Error);
        return;
    }
    animation_.loadTrace("DFS", res.trace, true);
    logDebugTrace("DFS", res.trace);
    if (hasTarget && !res.value.found) {
        setStatus(res.errorMessage, ToastKind::Error);
    } else if (hasTarget) {
        setStatus("DFS: valor " + std::to_string(target) + " encontrado en " +
                      std::to_string(res.value.comparisons) + " pasos.",
                  ToastKind::Success);
    } else {
        setStatus("DFS completado (" + std::to_string(res.value.visitedOrder.size()) + " nodos).",
                  ToastKind::Success);
    }
}

void WindowManager::handleLcaRequest(int keyA, int keyB) {
    const OperationResult<PathOutcome> res = tree_.findLowestCommonAncestorPath(keyA, keyB);
    if (!res.ok) {
        setStatus(res.errorMessage, ToastKind::Error);
        return;
    }
    canvas_.setHighlightedPath(res.value.pathKeys, res.value.lcaKey, true);
    animation_.loadTrace("Ruta y LCA", res.trace, true);
    setStatus("LCA(" + std::to_string(keyA) + ", " + std::to_string(keyB) +
                  ") = " + std::to_string(res.value.lcaKey) +
                  " · Distancia: " + std::to_string(res.value.distance) + " aristas.",
              ToastKind::Success);
}

void WindowManager::executeQuickCommand(const std::string& rawCommand) {
    const ParsedCommand cmd = parseQuickCommand(rawCommand);
    if (cmd.kind == QuickCommandKind::Invalid) {
        setStatus(cmd.errorMessage, ToastKind::Error);
        return;
    }

    switch (cmd.kind) {
    case QuickCommandKind::Insert: {
        const OperationResult<DynamicArray<int>> parsed = parseIntegerBatch(cmd.argument);
        if (!parsed.ok) {
            setStatus(parsed.errorMessage, ToastKind::Error);
            return;
        }
        handleInsertBatchList(parsed.value, "Insertar (Ctrl+K)");
        break;
    }
    case QuickCommandKind::Remove:
        handleRemoveRequest(cmd.firstInt);
        break;
    case QuickCommandKind::SearchBinary:
        handleSearchBinary(cmd.firstInt);
        break;
    case QuickCommandKind::SearchBFS:
        handleSearchBfs(cmd.hasFirstInt, cmd.firstInt);
        break;
    case QuickCommandKind::SearchDFS:
        handleSearchDfs(cmd.hasFirstInt, cmd.firstInt);
        break;
    case QuickCommandKind::LcaPath:
        handleLcaRequest(cmd.firstInt, cmd.secondInt);
        break;
    case QuickCommandKind::TraversePreOrder: {
        const OperationResult<DynamicArray<int>> res = traversePreOrder(tree_.root());
        if (!res.ok) {
            setStatus(res.errorMessage, ToastKind::Error);
        } else {
            animation_.loadTrace("Pre-orden", res.trace, true);
            setStatus("Pre-orden: " + formatIntArray(res.value), ToastKind::Success);
        }
        break;
    }
    case QuickCommandKind::TraverseInOrder: {
        const OperationResult<DynamicArray<int>> res = traverseInOrder(tree_.root());
        if (!res.ok) {
            setStatus(res.errorMessage, ToastKind::Error);
        } else {
            animation_.loadTrace("In-orden", res.trace, true);
            setStatus("In-orden: " + formatIntArray(res.value), ToastKind::Success);
        }
        break;
    }
    case QuickCommandKind::TraversePostOrder: {
        const OperationResult<DynamicArray<int>> res = traversePostOrder(tree_.root());
        if (!res.ok) {
            setStatus(res.errorMessage, ToastKind::Error);
        } else {
            animation_.loadTrace("Post-orden", res.trace, true);
            setStatus("Post-orden: " + formatIntArray(res.value), ToastKind::Success);
        }
        break;
    }
    case QuickCommandKind::ModeAVL:
        if (!cachedTreeMetrics_.isBalanced) {
            openAvlConfirmModal_ = true;
        } else {
            tree_.setMode(TreeMode::AutoAVL);
            setStatus("Modo AVL automático activado.", ToastKind::Success);
        }
        break;
    case QuickCommandKind::ModeABB:
        tree_.setMode(TreeMode::StandardBST);
        setStatus("Modo cambiado a ABB manual.", ToastKind::Info);
        break;
    case QuickCommandKind::BalanceManual: {
        history_.recordState(tree_, "Balancear árbol");
        const OperationResult<bool> res = tree_.balanceManually();
        refreshTreeMetrics();
        animation_.loadTrace("Balanceo manual O(n)", res.trace, true);
        canvas_.syncLayout(tree_.root(), animation_.speed());
        canvas_.centerView(lastCanvasSize_);
        setStatus("Árbol balanceado manualmente en O(n).", ToastKind::Success);
        break;
    }
    case QuickCommandKind::GenerateRandom: {
        const int count = cmd.hasFirstInt ? cmd.firstInt : randomCount_;
        const DynamicArray<int> keys =
            generateUniqueRandomKeys(static_cast<std::size_t>(count), 1, 999);
        SavedTreeData data;
        data.mode = tree_.mode();
        data.keys = keys;
        loadTreeData(data, "Árbol aleatorio generado con " + std::to_string(keys.size()) + " nodos.");
        break;
    }
    case QuickCommandKind::Undo:
        handleUndo();
        break;
    case QuickCommandKind::Redo:
        handleRedo();
        break;
    case QuickCommandKind::ExportSvg: {
        const OperationResult<bool> res =
            exportTreeToSvg(cmd.argument, tree_, theme_ == ThemeKind::Dark);
        if (!res.ok) {
            setStatus(res.errorMessage, ToastKind::Error);
        } else {
            setStatus("SVG exportado en '" + cmd.argument + "'.", ToastKind::Success);
        }
        break;
    }
    case QuickCommandKind::SaveFile: {
        FileTreeRepository repo;
        const OperationResult<bool> res =
            repo.save(cmd.argument, FileTreeRepository::extractFromTree(tree_));
        if (!res.ok) {
            setStatus(res.errorMessage, ToastKind::Error);
        } else {
            setStatus("Guardado en '" + cmd.argument + "'.", ToastKind::Success);
        }
        break;
    }
    case QuickCommandKind::LoadFile: {
        FileTreeRepository repo;
        const OperationResult<SavedTreeData> res = repo.load(cmd.argument);
        if (!res.ok) {
            setStatus(res.errorMessage, ToastKind::Error);
        } else {
            loadTreeData(res.value, "Cargado desde '" + cmd.argument + "'.");
        }
        break;
    }
    case QuickCommandKind::ToggleTheme:
        theme_ = (theme_ == ThemeKind::Dark) ? ThemeKind::Light : ThemeKind::Dark;
        applyImGuiTheme(theme_);
        break;
    case QuickCommandKind::ToggleCompare:
        compareMode_ = !compareMode_;
        if (compareMode_) {
            syncShadowBst();
        }
        break;
    case QuickCommandKind::TogglePseudocode:
        showPseudocode_ = !showPseudocode_;
        break;
    case QuickCommandKind::CenterView:
        canvas_.centerView(lastCanvasSize_);
        break;
    case QuickCommandKind::ClearTree:
        if (!tree_.isEmpty()) {
            history_.recordState(tree_, "Limpiar lienzo");
        }
        tree_.clear();
        insertionOrder_.clear();
        syncShadowBst();
        animation_.clear();
        canvas_.clearHighlights();
        canvas_.clearSelection();
        canvas_.syncLayout(tree_.root(), animation_.speed());
        setStatus("Lienzo limpiado.", ToastKind::Info);
        break;
    case QuickCommandKind::Invalid:
        break;
    }
}

void WindowManager::setStatus(const std::string& message, ToastKind kind) {
    toast_.show(message, kind);
}

void WindowManager::logDebugTrace(const std::string& label,
                                  const DynamicArray<AnimationStep>& trace) const {
    if (!debugMode_) {
        return;
    }
    std::cerr << "[debug] " << label << " (" << trace.size() << " pasos)\n";
    for (std::size_t i = 0; i < trace.size(); ++i) {
        std::cerr << "  - [" << stepKindToString(trace[i].kind) << "] " << trace[i].message
                  << "\n";
    }
}

}
