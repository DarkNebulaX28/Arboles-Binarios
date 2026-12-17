#include "Visualization/WindowManager.hpp"

#include "InputValidation/InputValidator.hpp"
#include "Persistence/FileTreeRepository.hpp"
#include "TreeCore/GraphSearch/GraphSearch.hpp"
#include "TreeCore/Traversals/TreeTraversals.hpp"
#include "Visualization/UiComponents.hpp"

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

    fonts_ = loadBestAvailableFont(16.0f);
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
        glClearColor(0.95f, 0.96f, 0.98f, 1.0f);
    } else {
        glClearColor(0.06f, 0.09f, 0.16f, 1.0f);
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
    constexpr float kTopBarH = 54.0f;
    constexpr float kBottomBarH = 96.0f;
    constexpr float kLeftPanelW = 324.0f;
    const float middleH = (workSize.y - kTopBarH - kBottomBarH > 140.0f)
                              ? (workSize.y - kTopBarH - kBottomBarH)
                              : 140.0f;
    const float canvasW = (workSize.x - kLeftPanelW > 240.0f) ? (workSize.x - kLeftPanelW) : 240.0f;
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
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 10.0f));
    ImGui::Begin("##TopBar", nullptr, fixedFlags);
    ImGui::PopStyleVar();

    // Marca con isotipo vectorial
    const ImVec2 iconPos = ImGui::GetCursorScreenPos();
    drawBrandIcon(ImGui::GetWindowDrawList(),
                  ImVec2(iconPos.x, iconPos.y + 3.0f),
                  26.0f,
                  colors.accentPrimary,
                  colors.nodeFill);
    ImGui::Dummy(ImVec2(30.0f, 26.0f));
    ImGui::SameLine(0.0f, 8.0f);

    if (fonts_.bold != nullptr) {
        ImGui::PushFont(fonts_.bold);
    }
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted("Arboris");
    if (fonts_.bold != nullptr) {
        ImGui::PopFont();
    }
    ImGui::SameLine(0.0f, 8.0f);
    ImGui::TextDisabled("ABB / AVL");

    ImGui::SameLine(0.0f, 20.0f);

    // Selector segmentado de modo
    const bool isAutoAvl = (tree_.mode() == TreeMode::AutoAVL);
    if (styledButton("AVL Automático",
                     isAutoAvl ? ButtonVariant::Primary : ButtonVariant::Secondary,
                     colors)) {
        if (!isAutoAvl) {
            if (!tree_.metrics().isBalanced) {
                openAvlConfirmModal_ = true;
            } else {
                tree_.setMode(TreeMode::AutoAVL);
                setStatus("Modo AVL automático activado.", false);
            }
        }
    }
    ImGui::SameLine(0.0f, 4.0f);
    if (styledButton("ABB Manual",
                     !isAutoAvl ? ButtonVariant::Primary : ButtonVariant::Secondary,
                     colors)) {
        if (isAutoAvl) {
            tree_.setMode(TreeMode::StandardBST);
            setStatus("Modo cambiado a ABB manual (sin rotaciones automáticas).", false);
        }
    }

    ImGui::SameLine(0.0f, 18.0f);
    ImGui::SetNextItemWidth(260.0f);
    const char* previewName =
        (!presets_.isEmpty() && selectedPresetIndex_ < static_cast<int>(presets_.size()))
            ? presets_[static_cast<std::size_t>(selectedPresetIndex_)].name.c_str()
            : "Ejemplos académicos";
    if (ImGui::BeginCombo("##PresetsCombo", previewName)) {
        for (std::size_t i = 0; i < presets_.size(); ++i) {
            const bool isSelected = (static_cast<int>(i) == selectedPresetIndex_);
            if (ImGui::Selectable(presets_[i].name.c_str(), isSelected)) {
                selectedPresetIndex_ = static_cast<int>(i);
                SavedTreeData data;
                data.mode = presets_[i].recommendedMode;
                data.keys = presets_[i].keys;
                loadTreeData(data, "Ejemplo cargado: " + presets_[i].name);
            }
            if (ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s", presets_[i].description.c_str());
            }
            if (isSelected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }

    // Acciones a la derecha
    const float rightControlsW = 215.0f;
    const float targetRightX = pos.x + width - rightControlsW - 14.0f;
    if (targetRightX > ImGui::GetCursorScreenPos().x + 20.0f) {
        ImGui::SameLine();
        ImGui::SetCursorScreenPos(ImVec2(targetRightX, ImGui::GetCursorScreenPos().y));
    } else {
        ImGui::SameLine(0.0f, 12.0f);
    }

    const char* themeLabel = (theme_ == ThemeKind::Dark) ? "Tema: Oscuro" : "Tema: Claro";
    if (styledButton(themeLabel, ButtonVariant::Secondary, colors, ImVec2(122.0f, 0.0f))) {
        theme_ = (theme_ == ThemeKind::Dark) ? ThemeKind::Light : ThemeKind::Dark;
        applyImGuiTheme(theme_);
    }

    ImGui::SameLine(0.0f, 8.0f);
    if (styledButton("? Ayuda", ButtonVariant::Ghost, colors, ImVec2(82.0f, 0.0f))) {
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
    ImGui::Begin("##OperationsPanel", nullptr, fixedFlags);

    // 1. Tarjeta de Nodos (Insertar / Eliminar)
    if (beginSectionCard("##CardNodes", "Nodos", colors, fonts_)) {
        ImGui::SetNextItemWidth(-1.0f);
        const bool pressedEnter = ImGui::InputTextWithHint("##InsertInput",
                                                           "Ej: 50 o 50, 25, 75",
                                                           inputBuffer_,
                                                           sizeof(inputBuffer_),
                                                           ImGuiInputTextFlags_EnterReturnsTrue);
        const float halfW = (ImGui::GetContentRegionAvail().x - 8.0f) * 0.5f;
        if (styledButton("+ Insertar", ButtonVariant::Primary, colors, ImVec2(halfW, 0.0f)) ||
            pressedEnter) {
            handleInsertInput();
        }
        ImGui::SameLine();
        if (styledButton("Eliminar", ButtonVariant::Danger, colors, ImVec2(halfW, 0.0f))) {
            const OperationResult<int> parsed = parseSingleInteger(inputBuffer_);
            if (!parsed.ok) {
                setStatus(parsed.errorMessage, true);
            } else {
                handleRemoveRequest(parsed.value);
            }
        }
    }
    endSectionCard();

    ImGui::Spacing();

    // 2. Tarjeta de Busquedas (Binaria, BFS, DFS)
    if (beginSectionCard("##CardSearch", "Búsquedas", colors, fonts_)) {
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputTextWithHint(
            "##SearchInput", "Clave (vacío = recorrer todo)", searchBuffer_, sizeof(searchBuffer_));

        if (styledButton("Binaria (ABB)", ButtonVariant::Secondary, colors, ImVec2(-1.0f, 0.0f))) {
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
                        setStatus("Búsqueda Binaria: valor " + std::to_string(parsed.value) +
                                      " encontrado en " + std::to_string(res.value.comparisons) +
                                      " comparaciones.",
                                  false);
                    } else {
                        setStatus(res.errorMessage, true);
                    }
                }
            }
        }

        const float halfW = (ImGui::GetContentRegionAvail().x - 8.0f) * 0.5f;
        if (styledButton("Anchura (BFS)", ButtonVariant::Secondary, colors, ImVec2(halfW, 0.0f))) {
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
                    animation_.loadTrace("Búsqueda por Anchura (BFS)", res.trace, true);
                    logDebugTrace("BFS", res.trace);
                    if (hasTarget && !res.value.found) {
                        setStatus(res.errorMessage, true);
                    } else {
                        setStatus("BFS ejecutado (" +
                                      std::to_string(res.value.visitedOrder.size()) +
                                      " nodos visitados).",
                                  false);
                    }
                }
            }
        }
        ImGui::SameLine();
        if (styledButton(
                "Profundidad (DFS)", ButtonVariant::Secondary, colors, ImVec2(halfW, 0.0f))) {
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
                    animation_.loadTrace("Búsqueda por Profundidad (DFS)", res.trace, true);
                    logDebugTrace("DFS", res.trace);
                    if (hasTarget && !res.value.found) {
                        setStatus(res.errorMessage, true);
                    } else {
                        setStatus("DFS ejecutado (" +
                                      std::to_string(res.value.visitedOrder.size()) +
                                      " nodos visitados).",
                                  false);
                    }
                }
            }
        }
    }
    endSectionCard();

    ImGui::Spacing();

    // 3. Tarjeta de Recorridos sistematicos
    if (beginSectionCard("##CardTraversals", "Recorridos", colors, fonts_)) {
        const float thirdW = (ImGui::GetContentRegionAvail().x - 16.0f) / 3.0f;
        if (styledButton("Pre-orden", ButtonVariant::Secondary, colors, ImVec2(thirdW, 0.0f))) {
            const OperationResult<DynamicArray<int>> res = traversePreOrder(tree_.root());
            if (!res.ok) {
                setStatus(res.errorMessage, true);
            } else {
                animation_.loadTrace("Recorrido Pre-orden", res.trace, true);
                setStatus("Pre-orden: " + formatIntArray(res.value), false);
            }
        }
        ImGui::SameLine();
        if (styledButton("In-orden", ButtonVariant::Secondary, colors, ImVec2(thirdW, 0.0f))) {
            const OperationResult<DynamicArray<int>> res = traverseInOrder(tree_.root());
            if (!res.ok) {
                setStatus(res.errorMessage, true);
            } else {
                animation_.loadTrace("Recorrido In-orden", res.trace, true);
                setStatus("In-orden: " + formatIntArray(res.value), false);
            }
        }
        ImGui::SameLine();
        if (styledButton("Post-orden", ButtonVariant::Secondary, colors, ImVec2(thirdW, 0.0f))) {
            const OperationResult<DynamicArray<int>> res = traversePostOrder(tree_.root());
            if (!res.ok) {
                setStatus(res.errorMessage, true);
            } else {
                animation_.loadTrace("Recorrido Post-orden", res.trace, true);
                setStatus("Post-orden: " + formatIntArray(res.value), false);
            }
        }
    }
    endSectionCard();

    ImGui::Spacing();

    // 4. Tarjeta de Balanceo y generador rapido
    if (beginSectionCard("##CardUtilities", "Balanceo y generador", colors, fonts_)) {
        const bool isAutoAvl = (tree_.mode() == TreeMode::AutoAVL);
        if (isAutoAvl) {
            drawStatusPill("Balanceo automático AVL: ACTIVO", colors.stateFound, colors, fonts_);
        } else {
            if (styledButton(
                    "Balancear árbol ahora", ButtonVariant::Success, colors, ImVec2(-1.0f, 0.0f))) {
                const OperationResult<bool> res = tree_.balanceManually();
                animation_.loadTrace("Balanceo manual O(n)", res.trace, true);
                canvas_.syncLayout(tree_.root(), animation_.speed());
                canvas_.centerView(canvasSize);
                setStatus("Árbol balanceado manualmente en O(n).", false);
            }
        }

        ImGui::SetNextItemWidth(105.0f);
        ImGui::SliderInt("##RandomCount", &randomCount_, 1, 50, "N=%d");
        ImGui::SameLine();
        if (styledButton("Generar aleatorio", ButtonVariant::Secondary, colors, ImVec2(-1.0f, 0.0f))) {
            const DynamicArray<int> keys =
                generateUniqueRandomKeys(static_cast<std::size_t>(randomCount_), 1, 999);
            SavedTreeData data;
            data.mode = tree_.mode();
            data.keys = keys;
            loadTreeData(data,
                         "Árbol aleatorio generado con " + std::to_string(keys.size()) + " nodos.");
        }

        if (styledButton("Limpiar lienzo", ButtonVariant::Danger, colors, ImVec2(-1.0f, 0.0f))) {
            tree_.clear();
            animation_.clear();
            canvas_.clearSelection();
            canvas_.syncLayout(tree_.root(), animation_.speed());
            setStatus("Árbol limpiado.", false);
        }
    }
    endSectionCard();

    ImGui::Spacing();

    // 5. Seccion colapsable de archivo .arboris
    if (ImGui::CollapsingHeader("Archivo (.arboris)")) {
        ImGui::SetNextItemWidth(-1.0f);
        ImGui::InputTextWithHint(
            "##FilePath", "Archivo .arboris", filePathBuffer_, sizeof(filePathBuffer_));
        const float halfW = (ImGui::GetContentRegionAvail().x - 8.0f) * 0.5f;
        if (styledButton("Guardar", ButtonVariant::Secondary, colors, ImVec2(halfW, 0.0f))) {
            FileTreeRepository repo;
            const SavedTreeData data = FileTreeRepository::extractFromTree(tree_);
            const OperationResult<bool> res = repo.save(filePathBuffer_, data);
            if (!res.ok) {
                setStatus(res.errorMessage, true);
            } else {
                setStatus("Árbol guardado en '" + std::string(filePathBuffer_) + "'.", false);
            }
        }
        ImGui::SameLine();
        if (styledButton("Cargar", ButtonVariant::Secondary, colors, ImVec2(halfW, 0.0f))) {
            FileTreeRepository repo;
            const OperationResult<SavedTreeData> res = repo.load(filePathBuffer_);
            if (!res.ok) {
                setStatus(res.errorMessage, true);
            } else {
                loadTreeData(res.value,
                             "Árbol cargado desde '" + std::string(filePathBuffer_) + "'.");
            }
        }
    }

    ImGui::Spacing();
    drawFeedbackBanner(statusMessage_, statusIsError_, colors);

    ImGui::End();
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

    // Estado vacio interactivo centrado
    if (tree_.isEmpty()) {
        const float cardW = 360.0f;
        const float cardH = 148.0f;
        ImGui::SetCursorScreenPos(ImVec2(canvasPos.x + (canvasSize.x - cardW) * 0.5f,
                                         canvasPos.y + (canvasSize.y - cardH) * 0.5f));
        ImGui::PushStyleColor(ImGuiCol_ChildBg, colors.hudBg);
        ImGui::PushStyleColor(ImGuiCol_Border, colors.borderSubtle);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18.0f, 16.0f));
        if (ImGui::BeginChild("##EmptyCanvasCard",
                              ImVec2(cardW, cardH),
                              ImGuiChildFlags_Borders,
                              ImGuiWindowFlags_NoScrollbar)) {
            if (fonts_.bold != nullptr) {
                ImGui::PushFont(fonts_.bold);
            }
            ImGui::TextUnformatted("El lienzo está vacío");
            if (fonts_.bold != nullptr) {
                ImGui::PopFont();
            }
            ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
            ImGui::TextWrapped(
                "Inserta números desde el panel izquierdo o comienza con un ejemplo rápido:");
            ImGui::PopStyleColor();
            ImGui::Spacing();
            const float btnW = (ImGui::GetContentRegionAvail().x - 8.0f) * 0.5f;
            if (styledButton("Cargar ejemplo", ButtonVariant::Primary, colors, ImVec2(btnW, 0.0f))) {
                if (!presets_.isEmpty()) {
                    SavedTreeData data;
                    data.mode = presets_[0].recommendedMode;
                    data.keys = presets_[0].keys;
                    loadTreeData(data, "Ejemplo cargado: " + presets_[0].name);
                }
            }
            ImGui::SameLine();
            if (styledButton(
                    "Aleatorio (12)", ButtonVariant::Secondary, colors, ImVec2(btnW, 0.0f))) {
                const DynamicArray<int> keys = generateUniqueRandomKeys(12U, 1, 999);
                SavedTreeData data;
                data.mode = tree_.mode();
                data.keys = keys;
                loadTreeData(data, "Árbol aleatorio generado con 12 nodos.");
            }
        }
        ImGui::EndChild();
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(2);
    }

    // HUD Superior Izquierdo: Pildoras de metricas
    const TreeMetrics metrics = tree_.metrics();
    ImGui::SetCursorScreenPos(ImVec2(canvasPos.x + 14.0f, canvasPos.y + 12.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, colors.hudBg);
    ImGui::PushStyleColor(ImGuiCol_Border, colors.borderSubtle);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.0f, 8.0f));
    if (ImGui::BeginChild("##MetricsHud",
                          ImVec2(0.0f, 0.0f),
                          ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeX |
                              ImGuiChildFlags_AutoResizeY,
                          ImGuiWindowFlags_NoScrollbar)) {
        char bufN[32];
        std::snprintf(bufN, sizeof(bufN), "Nodos: %zu", metrics.nodeCount);
        drawStatusPill(bufN, colors.accentPrimary, colors, fonts_);
        ImGui::SameLine(0.0f, 0.0f);

        char bufH[32];
        std::snprintf(bufH, sizeof(bufH), "Altura: %d", metrics.height);
        drawStatusPill(bufH, colors.stateVisited, colors, fonts_);
        ImGui::SameLine(0.0f, 0.0f);

        const char* balText =
            !metrics.hasKeys ? "Vacío" : (metrics.isBalanced ? "Balanceado" : "Desequilibrado");
        const ImU32 balCol = !metrics.hasKeys
                                 ? colors.nodeBorder
                                 : (metrics.isBalanced ? colors.stateFound : colors.stateImbalanced);
        drawStatusPill(balText, balCol, colors, fonts_);

        if (metrics.hasKeys) {
            ImGui::SameLine(0.0f, 0.0f);
            char bufRange[48];
            std::snprintf(bufRange, sizeof(bufRange), "Min %d / Max %d", metrics.minKey, metrics.maxKey);
            drawStatusPill(bufRange, colors.nodeBorder, colors, fonts_);
        }
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(2);

    // HUD Inferior Izquierdo: Inspeccion del nodo seleccionado
    if (canvas_.hasSelectedKey()) {
        SnapshotNode info;
        if (tree_.findNodeInfo(canvas_.selectedKey(), info)) {
            ImGui::SetCursorScreenPos(
                ImVec2(canvasPos.x + 14.0f, canvasPos.y + canvasSize.y - 68.0f));
            ImGui::PushStyleColor(ImGuiCol_ChildBg, colors.hudBg);
            ImGui::PushStyleColor(ImGuiCol_Border, colors.accentPrimary);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(12.0f, 9.0f));
            if (ImGui::BeginChild("##InspectHud",
                                  ImVec2(0.0f, 0.0f),
                                  ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeX |
                                      ImGuiChildFlags_AutoResizeY,
                                  ImGuiWindowFlags_NoScrollbar)) {
                const std::string pStr = info.hasParent ? std::to_string(info.parentKey) : "-";
                const std::string lStr = info.hasLeft ? std::to_string(info.leftKey) : "-";
                const std::string rStr = info.hasRight ? std::to_string(info.rightKey) : "-";

                if (fonts_.bold != nullptr) {
                    ImGui::PushFont(fonts_.bold);
                }
                ImGui::AlignTextToFramePadding();
                ImGui::Text("Nodo %d", info.key);
                if (fonts_.bold != nullptr) {
                    ImGui::PopFont();
                }
                ImGui::SameLine(0.0f, 12.0f);
                ImGui::Text("h=%d  |  FE=%d  |  Padre=%s  |  Izq=%s  |  Der=%s",
                            info.height,
                            info.balanceFactor,
                            pStr.c_str(),
                            lStr.c_str(),
                            rStr.c_str());
                ImGui::SameLine(0.0f, 12.0f);
                if (styledButton("Eliminar", ButtonVariant::Danger, colors)) {
                    handleRemoveRequest(info.key);
                }
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::PopStyleColor(2);
        }
    }

    // HUD Inferior Derecho: Barra de camara flotante
    const float camHudW = 228.0f;
    ImGui::SetCursorScreenPos(
        ImVec2(canvasPos.x + canvasSize.x - camHudW - 14.0f, canvasPos.y + canvasSize.y - 52.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, colors.hudBg);
    ImGui::PushStyleColor(ImGuiCol_Border, colors.borderSubtle);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8.0f, 6.0f));
    if (ImGui::BeginChild("##CameraHud",
                          ImVec2(camHudW, 40.0f),
                          ImGuiChildFlags_Borders,
                          ImGuiWindowFlags_NoScrollbar)) {
        if (styledButton("-", ButtonVariant::Secondary, colors, ImVec2(32.0f, 0.0f))) {
            canvas_.zoomOut(canvasSize);
        }
        ImGui::SameLine(0.0f, 6.0f);
        ImGui::AlignTextToFramePadding();
        ImGui::Text("%3d%%", canvas_.zoomPercent());
        ImGui::SameLine(0.0f, 6.0f);
        if (styledButton("+", ButtonVariant::Secondary, colors, ImVec2(32.0f, 0.0f))) {
            canvas_.zoomIn(canvasSize);
        }
        ImGui::SameLine(0.0f, 8.0f);
        if (styledButton("Centrar", ButtonVariant::Secondary, colors, ImVec2(82.0f, 0.0f))) {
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
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 10.0f));
    ImGui::Begin("##PlayerBar", nullptr, fixedFlags);
    ImGui::PopStyleVar();

    if (styledButton("|<", ButtonVariant::Secondary, colors)) {
        animation_.jumpToStart();
    }
    ImGui::SameLine(0.0f, 5.0f);
    if (styledButton("<", ButtonVariant::Secondary, colors)) {
        animation_.stepBackward();
    }
    ImGui::SameLine(0.0f, 5.0f);
    if (styledButton(animation_.isPlaying() ? "Pausar" : "Reproducir",
                     ButtonVariant::Primary,
                     colors,
                     ImVec2(102.0f, 0.0f))) {
        animation_.togglePlayPause();
    }
    ImGui::SameLine(0.0f, 5.0f);
    if (styledButton(">", ButtonVariant::Secondary, colors)) {
        animation_.stepForward();
    }
    ImGui::SameLine(0.0f, 5.0f);
    if (styledButton(">|", ButtonVariant::Secondary, colors)) {
        animation_.jumpToEnd();
    }

    ImGui::SameLine(0.0f, 16.0f);
    const float currentSpeed = animation_.speed();
    const float presetSpeeds[] = {0.5f, 1.0f, 2.0f, 4.0f};
    const char* presetLabels[] = {"0.5x", "1x", "2x", "4x"};
    for (int i = 0; i < 4; ++i) {
        const bool active = (currentSpeed >= presetSpeeds[i] - 0.05f &&
                             currentSpeed <= presetSpeeds[i] + 0.05f);
        if (styledButton(presetLabels[i],
                         active ? ButtonVariant::Primary : ButtonVariant::Secondary,
                         colors)) {
            animation_.setSpeed(presetSpeeds[i]);
        }
        ImGui::SameLine(0.0f, 4.0f);
    }

    ImGui::SetNextItemWidth(110.0f);
    float speed = currentSpeed;
    if (ImGui::SliderFloat("##SpeedSlider", &speed, 0.25f, 4.0f, "%.2fx")) {
        animation_.setSpeed(speed);
    }

    const AnimationStep* step = animation_.currentStep();
    if (step != nullptr) {
        ImGui::SameLine(0.0f, 18.0f);
        const float progress =
            (animation_.totalSteps() > 0)
                ? (static_cast<float>(animation_.currentStepIndex() + 1) /
                   static_cast<float>(animation_.totalSteps()))
                : 0.0f;
        char overlay[48];
        std::snprintf(overlay,
                      sizeof(overlay),
                      "Paso %zu / %zu",
                      animation_.currentStepIndex() + 1,
                      animation_.totalSteps());
        ImGui::ProgressBar(progress, ImVec2(140.0f, 0.0f), overlay);

        ImGui::SameLine(0.0f, 14.0f);
        if (fonts_.bold != nullptr) {
            ImGui::PushFont(fonts_.bold);
        }
        ImGui::Text("[%s]", animation_.operationTitle().c_str());
        if (fonts_.bold != nullptr) {
            ImGui::PopFont();
        }
        ImGui::SameLine(0.0f, 8.0f);
        ImGui::Text("%s", step->message.c_str());

        const std::string seqText = formatIntArray(step->visitedSequence);
        const std::string frontierText = formatIntArray(step->frontier);
        ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
        ImGui::Text("Salida: %s    |    Cola / Pila: %s", seqText.c_str(), frontierText.c_str());
        ImGui::PopStyleColor();
    } else {
        ImGui::PushStyleColor(ImGuiCol_Text, colors.textSecondary);
        ImGui::TextUnformatted(
            "Sin traza activa. Atajos: [Espacio] Reproducir/Pausar  |  [<-/->] Paso  |  [F] "
            "Centrar  |  [Supr] Eliminar nodo seleccionado");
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
        if (styledButton(succLabel, ButtonVariant::Primary, colors, ImVec2(370.0f, 0.0f))) {
            executeRemoveWithStrategy(pendingDeleteKey_,
                                      TwoChildDeletionStrategy::InOrderSuccessor);
            ImGui::CloseCurrentPopup();
        }

        char predLabel[96];
        std::snprintf(predLabel,
                      sizeof(predLabel),
                      "Mayor de los menores (Predecesor in-orden: %d)",
                      pendingPredecessor_);
        if (styledButton(predLabel, ButtonVariant::Secondary, colors, ImVec2(370.0f, 0.0f))) {
            executeRemoveWithStrategy(pendingDeleteKey_,
                                      TwoChildDeletionStrategy::InOrderPredecessor);
            ImGui::CloseCurrentPopup();
        }

        if (styledButton("Cancelar", ButtonVariant::Ghost, colors, ImVec2(370.0f, 0.0f))) {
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
                "Balancear y activar AVL", ButtonVariant::Primary, colors, ImVec2(210.0f, 0.0f))) {
            const OperationResult<bool> res = tree_.balanceManually();
            tree_.setMode(TreeMode::AutoAVL);
            animation_.loadTrace("Balanceo al activar AVL", res.trace, true);
            canvas_.syncLayout(tree_.root(), animation_.speed());
            canvas_.centerView(canvasSize);
            setStatus("Árbol balanceado y modo AVL activado.", false);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (styledButton("Cancelar", ButtonVariant::Secondary, colors, ImVec2(120.0f, 0.0f))) {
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
        ImGui::BulletText("Clic en un nodo: inspeccionar clave, altura, FE, padre e hijos.");
        ImGui::BulletText("[Espacio]: Reproducir / Pausar  |  [<- / ->]: Paso anterior / siguiente.");
        ImGui::BulletText("[F] o [0]: Centrar vista  |  [Supr]: Eliminar nodo seleccionado.");
        ImGui::Spacing();
        ImGui::Text("Estados de nodo:");
        ImGui::BulletText("Ámbar (anillo pulsante): nodo en comparación / visita actual.");
        ImGui::BulletText("Esmeralda (doble anillo): nodo encontrado o recién insertado.");
        ImGui::BulletText("Cian (borde discontinuo): nodo en cola (BFS) o pila (DFS).");
        ImGui::BulletText("Índigo: nodo ya visitado.");
        ImGui::BulletText("Rojo (doble anillo): desequilibrio |FE| > 1 en modo ABB.");
        ImGui::BulletText("Violeta (arco de giro): pivote de rotación AVL (LL, RR, LR, RL).");
        ImGui::Spacing();
        if (styledButton("Cerrar", ButtonVariant::Primary, colors, ImVec2(140.0f, 0.0f))) {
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
