#include "Visualization/WindowManager.hpp"

#include "InputValidation/InputValidator.hpp"
#include "Persistence/FileTreeRepository.hpp"
#include "TreeCore/GraphSearch/GraphSearch.hpp"
#include "TreeCore/Traversals/TreeTraversals.hpp"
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

} // namespace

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

void WindowManager::loadTreeData(const SavedTreeData& data, const std::string& statusText) {
    tree_.clear();
    tree_.setMode(data.mode);

    DynamicArray<AnimationStep> combinedTrace;
    for (std::size_t i = 0; i < data.keys.size(); ++i) {
        const OperationResult<bool> res = tree_.insert(data.keys[i]);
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

    canvas_.clearSelection();
    canvas_.syncLayout(tree_.root(), animation_.speed());
    canvas_.centerView(lastCanvasSize_);
    setStatus(statusText, false);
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

    const float dt = ImGui::GetIO().DeltaTime;
    animation_.update(dt);
    canvas_.updateAnimation(dt);
    toast_.update(dt);

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const ImVec2 workPos = viewport->WorkPos;
    const ImVec2 workSize = viewport->WorkSize;
    constexpr float kTopBarH = 52.0f;
    constexpr float kBottomBarH = 82.0f;
    constexpr float kLeftPanelW = 304.0f;
    const float middleH = (workSize.y - kTopBarH - kBottomBarH > 160.0f)
                              ? (workSize.y - kTopBarH - kBottomBarH)
                              : 160.0f;
    const float canvasW = (workSize.x - kLeftPanelW > 260.0f) ? (workSize.x - kLeftPanelW) : 260.0f;
    lastCanvasSize_ = ImVec2(canvasW, middleH);

    handleKeyboardShortcuts(lastCanvasSize_);

    renderTopBar(workSize.x, kTopBarH, workPos);
    renderOperationsPanel(
        kLeftPanelW, middleH, ImVec2(workPos.x, workPos.y + kTopBarH), lastCanvasSize_);
    renderCanvasZone(canvasW, middleH, ImVec2(workPos.x + kLeftPanelW, workPos.y + kTopBarH));
    renderPlayerBar(workSize.x, kBottomBarH, ImVec2(workPos.x, workPos.y + kTopBarH + middleH));
    renderModals(lastCanvasSize_);

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void WindowManager::handleKeyboardShortcuts(const ImVec2& canvasSize) {
    if (ImGui::GetIO().WantTextInput || openTwoChildModal_ || openAvlConfirmModal_ ||
        openHelpModal_) {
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

    // Izquierda: Isotipo + Nombre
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

    // Centro: Selector segmentado con subrayado animado
    const char* modeLabels[] = {"AVL Automático", "ABB Manual"};
    int modeTabIdx = (tree_.mode() == TreeMode::AutoAVL) ? 0 : 1;
    const float approxTabsW = 248.0f;
    const float centerX = pos.x + (width - approxTabsW) * 0.5f;
    if (centerX > ImGui::GetCursorScreenPos().x + 20.0f) {
        ImGui::SameLine();
        ImGui::SetCursorScreenPos(ImVec2(centerX, pos.y + 9.0f));
    } else {
        ImGui::SameLine(0.0f, 20.0f);
    }

    if (underlineTabs("##ModeTabs", modeLabels, 2, modeTabIdx, colors, fonts_)) {
        if (modeTabIdx == 0) {
            if (!tree_.metrics().isBalanced) {
                openAvlConfirmModal_ = true;
            } else {
                tree_.setMode(TreeMode::AutoAVL);
                setStatus("Modo AVL automático activado.", false);
            }
        } else {
            tree_.setMode(TreeMode::StandardBST);
            setStatus("Modo cambiado a ABB manual (sin rotaciones automáticas).", false);
        }
    }

    // Derecha: Botones de tema y ayuda
    const float rightX = pos.x + width - 86.0f;
    ImGui::SameLine();
    ImGui::SetCursorScreenPos(ImVec2(rightX, pos.y + 10.0f));
    const IconKind themeIcon = (theme_ == ThemeKind::Dark) ? IconKind::Sun : IconKind::Moon;
    const char* themeTip =
        (theme_ == ThemeKind::Dark) ? "Cambiar a Tema Claro" : "Cambiar a Tema Oscuro";
    if (iconButton("##ThemeBtn", themeIcon, ButtonVariant::Ghost, colors, ImVec2(32.0f, 32.0f), themeTip)) {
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

    // Footer fijo en la parte inferior de la sidebar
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
            const OperationResult<bool> res = tree_.balanceManually();
            animation_.loadTrace("Balanceo manual O(n)", res.trace, true);
            canvas_.syncLayout(tree_.root(), animation_.speed());
            canvas_.centerView(canvasSize);
            setStatus("Árbol balanceado manualmente en O(n).", false);
        }
    }

    ImGui::SameLine(availW - 64.0f);
    if (styledButton("Limpiar", ButtonVariant::Ghost, colors, ImVec2(72.0f, 28.0f))) {
        tree_.clear();
        animation_.clear();
        canvas_.clearSelection();
        selectedPresetIndex_ = -1;
        canvas_.syncLayout(tree_.root(), animation_.speed());
        setStatus("Lienzo limpiado.", false);
    }

    ImGui::End();
}

void WindowManager::renderBuildTab(const ThemeColors& colors, const ImVec2& canvasSize) {
    if (fonts_.monoSmall != nullptr) {
        ImGui::PushFont(fonts_.monoSmall);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
    ImGui::TextUnformatted("Valores de nodos");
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
            setStatus(parsed.errorMessage, true);
        } else {
            handleRemoveRequest(parsed.value);
        }
    }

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
        const bool clicked = styledButton(
            chipLabel, ButtonVariant::Secondary, colors, ImVec2(halfW, 30.0f));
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
            "Pre-orden   (Raíz -> Izq -> Der)", ButtonVariant::Secondary, colors, ImVec2(-1.0f, 32.0f))) {
        const OperationResult<DynamicArray<int>> res = traversePreOrder(tree_.root());
        if (!res.ok) {
            setStatus(res.errorMessage, true);
        } else {
            animation_.loadTrace("Pre-orden", res.trace, true);
            setStatus("Pre-orden: " + formatIntArray(res.value), false);
        }
    }
    if (styledButton(
            "In-orden    (Izq -> Raíz -> Der)", ButtonVariant::Secondary, colors, ImVec2(-1.0f, 32.0f))) {
        const OperationResult<DynamicArray<int>> res = traverseInOrder(tree_.root());
        if (!res.ok) {
            setStatus(res.errorMessage, true);
        } else {
            animation_.loadTrace("In-orden", res.trace, true);
            setStatus("In-orden: " + formatIntArray(res.value), false);
        }
    }
    if (styledButton(
            "Post-orden  (Izq -> Der -> Raíz)", ButtonVariant::Secondary, colors, ImVec2(-1.0f, 32.0f))) {
        const OperationResult<DynamicArray<int>> res = traversePostOrder(tree_.root());
        if (!res.ok) {
            setStatus(res.errorMessage, true);
        } else {
            animation_.loadTrace("Post-orden", res.trace, true);
            setStatus("Post-orden: " + formatIntArray(res.value), false);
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

    if (styledButton("Búsqueda Binaria  ·  ABB", ButtonVariant::Primary, colors, ImVec2(-1.0f, 32.0f))) {
        const OperationResult<int> parsed = parseSingleInteger(searchBuffer_);
        if (!parsed.ok) {
            setStatus(parsed.errorMessage, true);
        } else {
            const OperationResult<SearchOutcome> res = tree_.searchBinary(parsed.value);
            if (!res.ok) {
                setStatus(res.errorMessage, true);
            } else {
                animation_.loadTrace("Búsqueda Binaria", res.trace, true);
                logDebugTrace("Búsqueda Binaria", res.trace);
                if (res.value.found) {
                    setStatus("Valor " + std::to_string(parsed.value) + " encontrado en " +
                                  std::to_string(res.value.comparisons) + " comparaciones.",
                              false);
                } else {
                    setStatus(res.errorMessage, true);
                }
            }
        }
    }

    if (styledButton("Anchura (BFS)  ·  Cola FIFO", ButtonVariant::Secondary, colors, ImVec2(-1.0f, 32.0f))) {
        const bool hasText = (searchBuffer_[0] != '\0');
        bool hasTarget = false;
        int target = 0;
        bool valid = true;
        if (hasText) {
            const OperationResult<int> parsed = parseSingleInteger(searchBuffer_);
            if (!parsed.ok) {
                setStatus(parsed.errorMessage, true);
                valid = false;
            } else {
                hasTarget = true;
                target = parsed.value;
            }
        }
        if (valid) {
            const OperationResult<SearchOutcome> res =
                breadthFirstSearch(tree_.root(), hasTarget, target);
            if (!res.ok) {
                setStatus(res.errorMessage, true);
            } else {
                animation_.loadTrace("BFS", res.trace, true);
                logDebugTrace("BFS", res.trace);
                if (hasTarget && !res.value.found) {
                    setStatus(res.errorMessage, true);
                } else {
                    setStatus("BFS completado (" +
                                  std::to_string(res.value.visitedOrder.size()) + " nodos).",
                              false);
                }
            }
        }
    }

    if (styledButton("Profundidad (DFS)  ·  Pila LIFO", ButtonVariant::Secondary, colors, ImVec2(-1.0f, 32.0f))) {
        const bool hasText = (searchBuffer_[0] != '\0');
        bool hasTarget = false;
        int target = 0;
        bool valid = true;
        if (hasText) {
            const OperationResult<int> parsed = parseSingleInteger(searchBuffer_);
            if (!parsed.ok) {
                setStatus(parsed.errorMessage, true);
                valid = false;
            } else {
                hasTarget = true;
                target = parsed.value;
            }
        }
        if (valid) {
            const OperationResult<SearchOutcome> res =
                depthFirstSearch(tree_.root(), hasTarget, target);
            if (!res.ok) {
                setStatus(res.errorMessage, true);
            } else {
                animation_.loadTrace("DFS", res.trace, true);
                logDebugTrace("DFS", res.trace);
                if (hasTarget && !res.value.found) {
                    setStatus(res.errorMessage, true);
                } else {
                    setStatus("DFS completado (" +
                                  std::to_string(res.value.visitedOrder.size()) + " nodos).",
                              false);
                }
            }
        }
    }
}

void WindowManager::renderFileTab(const ThemeColors& colors) {
    if (fonts_.monoSmall != nullptr) {
        ImGui::PushFont(fonts_.monoSmall);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
    ImGui::TextUnformatted("Guardar o cargar archivo (.arboris)");
    ImGui::PopStyleColor();
    if (fonts_.monoSmall != nullptr) {
        ImGui::PopFont();
    }

    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint(
        "##FilePath", "Archivo .arboris", filePathBuffer_, sizeof(filePathBuffer_));

    const float halfW = (ImGui::GetContentRegionAvail().x - 6.0f) * 0.5f;
    if (styledButton("Guardar", ButtonVariant::Primary, colors, ImVec2(halfW, 32.0f))) {
        FileTreeRepository repo;
        const SavedTreeData data = FileTreeRepository::extractFromTree(tree_);
        const OperationResult<bool> res = repo.save(filePathBuffer_, data);
        if (!res.ok) {
            setStatus(res.errorMessage, true);
        } else {
            setStatus("Árbol guardado en '" + std::string(filePathBuffer_) + "'.", false);
        }
    }
    ImGui::SameLine(0.0f, 6.0f);
    if (styledButton("Cargar", ButtonVariant::Secondary, colors, ImVec2(halfW, 32.0f))) {
        FileTreeRepository repo;
        const OperationResult<SavedTreeData> res = repo.load(filePathBuffer_);
        if (!res.ok) {
            setStatus(res.errorMessage, true);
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
    ImGui::TextUnformatted("Cantidad para generador aleatorio");
    ImGui::PopStyleColor();
    if (fonts_.monoSmall != nullptr) {
        ImGui::PopFont();
    }
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::SliderInt("##RandomSliderTab", &randomCount_, 1, 50, "N = %d nodos");

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    if (fonts_.monoSmall != nullptr) {
        ImGui::PushFont(fonts_.monoSmall);
    }
    ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
    ImGui::TextUnformatted("Atajos rápidos");
    ImGui::BulletText("Espacio: Reproducir / Pausar");
    ImGui::BulletText("Flechas Izq/Der: Paso a paso");
    ImGui::BulletText("F o Doble clic: Centrar cámara");
    ImGui::BulletText("Supr: Eliminar nodo seleccionado");
    ImGui::PopStyleColor();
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
    canvas_.render(tree_, animation_, colors, fonts_, canvasPos, canvasSize);

    // Estado vacio editorial cuando el lienzo no tiene nodos
    if (tree_.isEmpty()) {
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
                "Inserta claves desde el panel izquierdo o inicia al instante con una escena:");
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

    // HUD Top-Left: Strip minimalista de metricas
    const TreeMetrics metrics = tree_.metrics();
    ImGui::SetCursorScreenPos(ImVec2(canvasPos.x + 16.0f, canvasPos.y + 14.0f));
    if (fonts_.monoSmall != nullptr) {
        ImGui::PushFont(fonts_.monoSmall);
    }
    char stripText[96];
    if (metrics.hasKeys) {
        std::snprintf(stripText,
                      sizeof(stripText),
                      "%zu nodos  ·  Altura %d  ·  %s",
                      metrics.nodeCount,
                      metrics.height,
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
    drawList->AddRect(
        stripPos, ImVec2(stripPos.x + stripW, stripPos.y + stripH), colors.borderSubtle, 8.0f, 0, 1.0f);
    drawList->AddCircleFilled(ImVec2(stripPos.x + 14.0f, stripPos.y + stripH * 0.5f), 3.6f, dotColor);
    drawList->AddText(
        ImVec2(stripPos.x + 24.0f, stripPos.y + (stripH - stripTxtSz.y) * 0.5f),
        colors.textPrimary,
        stripText);
    if (fonts_.monoSmall != nullptr) {
        ImGui::PopFont();
    }

    // Toast Top-Center
    renderToastOverlay(toast_, canvasPos, canvasSize, colors, fonts_);

    // HUD Bottom-Left: Inspector de nodo seleccionado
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

    // HUD Bottom-Right: Dock de camara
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
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);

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

    // Izquierda: Controles de transporte vectoriales + selector de velocidad
    const float midY = pos.y + height * 0.5f;
    ImGui::SetCursorScreenPos(ImVec2(pos.x + 16.0f, midY - 14.0f));
    if (iconButton("##JumpStartBtn", IconKind::SkipBack, ButtonVariant::Ghost, colors, ImVec2(28.0f, 28.0f), "Inicio")) {
        animation_.jumpToStart();
    }
    ImGui::SameLine(0.0f, 4.0f);
    if (iconButton("##StepBackBtn", IconKind::StepBack, ButtonVariant::Ghost, colors, ImVec2(28.0f, 28.0f), "Paso anterior")) {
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
    if (iconButton("##StepFwdBtn", IconKind::StepForward, ButtonVariant::Ghost, colors, ImVec2(28.0f, 28.0f), "Paso siguiente")) {
        animation_.stepForward();
    }
    ImGui::SameLine(0.0f, 4.0f);
    if (iconButton("##JumpEndBtn", IconKind::SkipForward, ButtonVariant::Ghost, colors, ImVec2(28.0f, 28.0f), "Final")) {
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

    // Centro: Descripcion + Paso i / N + barra de progreso fina
    const float centerStartX = pos.x + 390.0f;
    const float rightAreaW = 350.0f;
    const float centerW = (pos.x + width - rightAreaW - centerStartX > 180.0f)
                              ? (pos.x + width - rightAreaW - centerStartX)
                              : 180.0f;

    const AnimationStep* step = animation_.currentStep();
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    if (step != nullptr) {
        ImGui::SetCursorScreenPos(ImVec2(centerStartX, pos.y + 18.0f));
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

        drawList->PushClipRect(
            ImVec2(centerStartX, pos.y + 14.0f),
            ImVec2(centerStartX + centerW - stepSz.x - 12.0f, pos.y + 42.0f),
            true);
        drawList->AddText(ImVec2(centerStartX, pos.y + 18.0f), colors.textPrimary, step->message.c_str());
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

        // Barra de progreso minimalista de 6px
        const float barY = pos.y + 46.0f;
        const float barH = 6.0f;
        const float frac =
            (animation_.totalSteps() > 0)
                ? (static_cast<float>(animation_.currentStepIndex() + 1) /
                   static_cast<float>(animation_.totalSteps()))
                : 0.0f;
        drawList->AddRectFilled(
            ImVec2(centerStartX, barY), ImVec2(centerStartX + centerW, barY + barH), colors.surfaceSunken, 99.0f);
        drawList->AddRect(
            ImVec2(centerStartX, barY), ImVec2(centerStartX + centerW, barY + barH), colors.borderSubtle, 99.0f, 0, 1.0f);
        if (frac > 0.0f) {
            drawList->AddRectFilled(ImVec2(centerStartX, barY),
                                    ImVec2(centerStartX + centerW * frac, barY + barH),
                                    colors.accentPrimary,
                                    99.0f);
        }

        // Derecha: Chips de Salida y Cola / Pila
        const float rightStartX = centerStartX + centerW + 24.0f;
        ImGui::SetCursorScreenPos(ImVec2(rightStartX, pos.y + 14.0f));
        drawValueChips("Salida", step->visitedSequence, colors.textPrimary, false, colors, fonts_, 6);

        ImGui::SetCursorScreenPos(ImVec2(rightStartX, pos.y + 45.0f));
        drawValueChips("Cola / Pila", step->frontier, colors.stateFrontier, true, colors, fonts_, 6);
    } else {
        ImGui::SetCursorScreenPos(ImVec2(centerStartX, midY - 8.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
        ImGui::TextUnformatted(
            "Sin traza activa  ·  [Espacio] Reproducir  ·  [<-/->] Paso  ·  [F] Centrar");
        ImGui::PopStyleColor();
    }

    ImGui::End();
}

void WindowManager::renderModals(const ImVec2& canvasSize) {
    const ThemeColors colors = getThemeColors(theme_);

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
            const OperationResult<bool> res = tree_.balanceManually();
            tree_.setMode(TreeMode::AutoAVL);
            animation_.loadTrace("Balanceo al activar AVL", res.trace, true);
            canvas_.syncLayout(tree_.root(), animation_.speed());
            canvas_.centerView(canvasSize);
            setStatus("Árbol balanceado y modo AVL activado.", false);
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
        ImGui::Text("Controles del lienzo y atajos de teclado:");
        ImGui::BulletText("Arrastrar con clic izquierdo o derecho: mover cámara (pan).");
        ImGui::BulletText("Rueda del ratón: zoom centrado en el cursor.");
        ImGui::BulletText("Doble clic en el fondo o tecla [F]: centrar vista.");
        ImGui::BulletText("Clic en un nodo: inspeccionar clave, altura, FE, padre e hijos.");
        ImGui::BulletText("[Espacio]: Reproducir / Pausar  |  [<- / ->]: Paso anterior / siguiente.");
        ImGui::BulletText("[Supr]: Eliminar nodo seleccionado.");
        ImGui::Spacing();
        ImGui::Text("Estados de nodo:");
        ImGui::BulletText("Ámbar (brillo + flujo): nodo en comparación / visita actual.");
        ImGui::BulletText("Esmeralda (doble anillo + onda): encontrado o recién insertado.");
        ImGui::BulletText("Cian (borde discontinuo): nodo en cola (BFS) o pila (DFS).");
        ImGui::BulletText("Índigo: nodo ya visitado.");
        ImGui::BulletText("Coral (doble anillo): desequilibrio |FE| > 1 en modo ABB.");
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
        setStatus(parsed.errorMessage, true);
        return;
    }

    const std::size_t currentCount = tree_.metrics().nodeCount;
    if (currentCount + parsed.value.size() > kMaxVisualNodes) {
        setStatus("Se alcanzó el límite visual de 250 nodos para mantener la fluidez del lienzo.",
                  true);
        return;
    }

    DynamicArray<AnimationStep> combinedTrace;
    std::size_t insertedCount = 0;
    std::string lastError;

    for (std::size_t i = 0; i < parsed.value.size(); ++i) {
        const OperationResult<bool> res = tree_.insert(parsed.value[i]);
        for (std::size_t j = 0; j < res.trace.size(); ++j) {
            combinedTrace.pushBack(res.trace[j]);
        }
        if (res.ok) {
            ++insertedCount;
        } else {
            lastError = res.errorMessage;
        }
    }

    canvas_.syncLayout(tree_.root(), animation_.speed());
    if (!combinedTrace.isEmpty()) {
        animation_.loadTrace("Inserción", combinedTrace, true);
        logDebugTrace("Inserción", combinedTrace);
    }

    if (insertedCount == 0 && !lastError.empty()) {
        setStatus(lastError, true);
    } else if (!lastError.empty()) {
        setStatus("Se insertaron " + std::to_string(insertedCount) + " nodos. Aviso: " + lastError,
                  false);
    } else {
        setStatus("Se insertaron " + std::to_string(insertedCount) + " nodo(s) correctamente.",
                  false);
    }
}

void WindowManager::handleInsertOneRandom() {
    if (tree_.metrics().nodeCount >= kMaxVisualNodes) {
        setStatus("Se alcanzó el límite visual de 250 nodos para mantener la fluidez del lienzo.",
                  true);
        return;
    }

    for (int attempt = 0; attempt < 20; ++attempt) {
        const DynamicArray<int> candidates = generateUniqueRandomKeys(8U, 1, 999);
        for (std::size_t i = 0; i < candidates.size(); ++i) {
            if (!tree_.contains(candidates[i])) {
                const OperationResult<bool> res = tree_.insert(candidates[i]);
                if (res.ok) {
                    animation_.loadTrace("Inserción aleatoria", res.trace, true);
                    logDebugTrace("Inserción aleatoria", res.trace);
                    canvas_.syncLayout(tree_.root(), animation_.speed());
                    setStatus("Nodo " + std::to_string(candidates[i]) + " insertado.", false);
                    return;
                }
            }
        }
    }
    setStatus("No se encontró un valor aleatorio disponible en [1, 999].", true);
}

void WindowManager::handleRemoveRequest(int key) {
    if (tree_.isEmpty()) {
        setStatus("El árbol está vacío. Inserta al menos un nodo para ejecutar esta operación.",
                  true);
        return;
    }
    if (!tree_.contains(key)) {
        setStatus("No se encontró el valor " + std::to_string(key) +
                      " en el árbol; no se realizaron cambios.",
                  true);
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
    const OperationResult<bool> res = tree_.remove(key, strategy);
    if (!res.ok) {
        setStatus(res.errorMessage, true);
        return;
    }
    animation_.loadTrace("Eliminación", res.trace, true);
    logDebugTrace("Eliminación", res.trace);
    canvas_.syncLayout(tree_.root(), animation_.speed());
    setStatus("Nodo " + std::to_string(key) + " eliminado correctamente.", false);
}

void WindowManager::setStatus(const std::string& message, bool isError) {
    statusMessage_ = message;
    statusIsError_ = isError;
    toast_.show(message, isError);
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

} // namespace arboris
