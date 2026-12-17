#include "Visualization/WindowManager.hpp"

#include "InputValidation/InputValidator.hpp"
#include "Persistence/FileTreeRepository.hpp"
#include "TreeCore/GraphSearch/GraphSearch.hpp"
#include "TreeCore/Traversals/TreeTraversals.hpp"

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
    constexpr float kTopBarH = 48.0f;
    constexpr float kBottomBarH = 98.0f;
    constexpr float kLeftPanelW = 305.0f;
    const float middleH = (workSize.y - kTopBarH - kBottomBarH > 120.0f)
                              ? (workSize.y - kTopBarH - kBottomBarH)
                              : 120.0f;
    const float canvasW = (workSize.x - kLeftPanelW > 200.0f) ? (workSize.x - kLeftPanelW) : 200.0f;
    lastCanvasSize_ = ImVec2(canvasW, middleH);

    renderTopBar(workSize.x, kTopBarH, workPos);
    renderOperationsPanel(
        kLeftPanelW, middleH, ImVec2(workPos.x, workPos.y + kTopBarH), lastCanvasSize_);
    renderCanvasZone(canvasW, middleH, ImVec2(workPos.x + kLeftPanelW, workPos.y + kTopBarH));
    renderPlayerBar(workSize.x, kBottomBarH, ImVec2(workPos.x, workPos.y + kTopBarH + middleH));
    renderModals(lastCanvasSize_);

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void WindowManager::renderTopBar(float width, float height, const ImVec2& pos) {
    const ImGuiWindowFlags fixedFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                        ImGuiWindowFlags_NoScrollbar;
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(ImVec2(width, height));
    ImGui::Begin("##TopBar", nullptr, fixedFlags);

    ImGui::AlignTextToFramePadding();
    ImGui::Text("Arboris");
    ImGui::SameLine(0.0f, 18.0f);
    ImGui::TextDisabled("|");
    ImGui::SameLine(0.0f, 12.0f);

    int modeIdx = (tree_.mode() == TreeMode::AutoAVL) ? 1 : 0;
    if (ImGui::RadioButton("AVL (Automático)", &modeIdx, 1)) {
        if (!tree_.metrics().isBalanced) {
            openAvlConfirmModal_ = true;
        } else {
            tree_.setMode(TreeMode::AutoAVL);
            setStatus("Modo AVL automático activado.", false);
        }
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("ABB (Manual)", &modeIdx, 0)) {
        tree_.setMode(TreeMode::StandardBST);
        setStatus("Modo cambiado a ABB estándar (sin rotaciones automáticas).", false);
    }

    ImGui::SameLine(0.0f, 20.0f);
    ImGui::SetNextItemWidth(250.0f);
    const char* previewName =
        (!presets_.isEmpty() && selectedPresetIndex_ < static_cast<int>(presets_.size()))
            ? presets_[static_cast<std::size_t>(selectedPresetIndex_)].name.c_str()
            : "Presets";
    if (ImGui::BeginCombo("##PresetsCombo", previewName)) {
        for (std::size_t i = 0; i < presets_.size(); ++i) {
            const bool isSelected = (static_cast<int>(i) == selectedPresetIndex_);
            if (ImGui::Selectable(presets_[i].name.c_str(), isSelected)) {
                selectedPresetIndex_ = static_cast<int>(i);
                SavedTreeData data;
                data.mode = presets_[i].recommendedMode;
                data.keys = presets_[i].keys;
                loadTreeData(data, "Preset cargado: " + presets_[i].name);
            }
            if (isSelected) {
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }

    ImGui::SameLine(0.0f, 16.0f);
    const char* themeLabel = (theme_ == ThemeKind::Dark) ? "Tema: Oscuro" : "Tema: Claro";
    if (ImGui::Button(themeLabel)) {
        theme_ = (theme_ == ThemeKind::Dark) ? ThemeKind::Light : ThemeKind::Dark;
        applyImGuiTheme(theme_);
    }

    ImGui::SameLine();
    if (ImGui::Button("Ayuda")) {
        openHelpModal_ = true;
    }

    ImGui::End();
}

void WindowManager::renderOperationsPanel(float width,
                                          float height,
                                          const ImVec2& pos,
                                          const ImVec2& canvasSize) {
    const ImGuiWindowFlags fixedFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse;
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(ImVec2(width, height));
    ImGui::Begin("##OperationsPanel", nullptr, fixedFlags);

    ImGui::Text("OPERACIONES");
    ImGui::Separator();
    ImGui::SetNextItemWidth(-1.0f);
    const bool pressedEnter = ImGui::InputTextWithHint("##InsertInput",
                                                       "Ej: 50 o 50, 25, 75",
                                                       inputBuffer_,
                                                       sizeof(inputBuffer_),
                                                       ImGuiInputTextFlags_EnterReturnsTrue);
    if (ImGui::Button("Insertar", ImVec2(138.0f, 0.0f)) || pressedEnter) {
        handleInsertInput();
    }
    ImGui::SameLine();
    if (ImGui::Button("Eliminar", ImVec2(138.0f, 0.0f))) {
        const OperationResult<int> parsed = parseSingleInteger(inputBuffer_);
        if (!parsed.ok) {
            setStatus(parsed.errorMessage, true);
        } else {
            handleRemoveRequest(parsed.value);
        }
    }

    if (canvas_.hasSelectedKey()) {
        char removeSelLabel[64];
        std::snprintf(
            removeSelLabel, sizeof(removeSelLabel), "Eliminar seleccionado (%d)", canvas_.selectedKey());
        if (ImGui::Button(removeSelLabel, ImVec2(-1.0f, 0.0f))) {
            handleRemoveRequest(canvas_.selectedKey());
        }
    }

    ImGui::Spacing();
    ImGui::Text("BÚSQUEDA (BINARIA / BFS / DFS)");
    ImGui::Separator();
    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint(
        "##SearchInput", "Clave (o vacío en BFS/DFS)", searchBuffer_, sizeof(searchBuffer_));

    if (ImGui::Button("Binaria (ABB)", ImVec2(-1.0f, 0.0f))) {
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

    if (ImGui::Button("Anchura (BFS)", ImVec2(138.0f, 0.0f))) {
        const bool hasText = (searchBuffer_[0] != '\0');
        bool hasTarget = false;
        int target = 0;
        if (hasText) {
            const OperationResult<int> parsed = parseSingleInteger(searchBuffer_);
            if (!parsed.ok) {
                setStatus(parsed.errorMessage, true);
                ImGui::End();
                return;
            }
            hasTarget = true;
            target = parsed.value;
        }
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
                setStatus("BFS ejecutado (" + std::to_string(res.value.visitedOrder.size()) +
                              " nodos visitados).",
                          false);
            }
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Profundidad (DFS)", ImVec2(138.0f, 0.0f))) {
        const bool hasText = (searchBuffer_[0] != '\0');
        bool hasTarget = false;
        int target = 0;
        if (hasText) {
            const OperationResult<int> parsed = parseSingleInteger(searchBuffer_);
            if (!parsed.ok) {
                setStatus(parsed.errorMessage, true);
                ImGui::End();
                return;
            }
            hasTarget = true;
            target = parsed.value;
        }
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
                setStatus("DFS ejecutado (" + std::to_string(res.value.visitedOrder.size()) +
                              " nodos visitados).",
                          false);
            }
        }
    }

    ImGui::Spacing();
    ImGui::Text("RECORRIDOS");
    ImGui::Separator();
    if (ImGui::Button("Pre-orden", ImVec2(90.0f, 0.0f))) {
        const OperationResult<DynamicArray<int>> res = traversePreOrder(tree_.root());
        if (!res.ok) {
            setStatus(res.errorMessage, true);
        } else {
            animation_.loadTrace("Recorrido Pre-orden", res.trace, true);
            setStatus("Pre-orden: " + formatIntArray(res.value), false);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("In-orden", ImVec2(90.0f, 0.0f))) {
        const OperationResult<DynamicArray<int>> res = traverseInOrder(tree_.root());
        if (!res.ok) {
            setStatus(res.errorMessage, true);
        } else {
            animation_.loadTrace("Recorrido In-orden", res.trace, true);
            setStatus("In-orden: " + formatIntArray(res.value), false);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Post-orden", ImVec2(90.0f, 0.0f))) {
        const OperationResult<DynamicArray<int>> res = traversePostOrder(tree_.root());
        if (!res.ok) {
            setStatus(res.errorMessage, true);
        } else {
            animation_.loadTrace("Recorrido Post-orden", res.trace, true);
            setStatus("Post-orden: " + formatIntArray(res.value), false);
        }
    }

    ImGui::Spacing();
    ImGui::Text("BALANCEO Y UTILIDADES");
    ImGui::Separator();
    const bool isAutoAvl = (tree_.mode() == TreeMode::AutoAVL);
    if (isAutoAvl) {
        ImGui::TextColored(ImVec4(0.06f, 0.73f, 0.51f, 1.0f),
                           "Balanceo automático AVL: ACTIVO");
    }
    ImGui::BeginDisabled(isAutoAvl);
    if (ImGui::Button("Balancear árbol", ImVec2(-1.0f, 0.0f))) {
        const OperationResult<bool> res = tree_.balanceManually();
        animation_.loadTrace("Balanceo manual O(n)", res.trace, true);
        canvas_.syncLayout(tree_.root(), animation_.speed());
        canvas_.centerView(canvasSize);
        setStatus("Árbol balanceado manualmente en O(n).", false);
    }
    ImGui::EndDisabled();

    ImGui::SetNextItemWidth(100.0f);
    ImGui::SliderInt("##RandomCount", &randomCount_, 1, 50, "N=%d");
    ImGui::SameLine();
    if (ImGui::Button("Aleatorio", ImVec2(-1.0f, 0.0f))) {
        const DynamicArray<int> keys =
            generateUniqueRandomKeys(static_cast<std::size_t>(randomCount_), 1, 999);
        SavedTreeData data;
        data.mode = tree_.mode();
        data.keys = keys;
        loadTreeData(data,
                     "Árbol aleatorio generado con " + std::to_string(keys.size()) + " nodos.");
    }

    ImGui::SetNextItemWidth(-1.0f);
    ImGui::InputTextWithHint(
        "##FilePath", "Archivo .arboris", filePathBuffer_, sizeof(filePathBuffer_));
    if (ImGui::Button("Guardar", ImVec2(138.0f, 0.0f))) {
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
    if (ImGui::Button("Cargar", ImVec2(138.0f, 0.0f))) {
        FileTreeRepository repo;
        const OperationResult<SavedTreeData> res = repo.load(filePathBuffer_);
        if (!res.ok) {
            setStatus(res.errorMessage, true);
        } else {
            loadTreeData(res.value,
                         "Árbol cargado desde '" + std::string(filePathBuffer_) + "'.");
        }
    }

    if (ImGui::Button("Limpiar árbol", ImVec2(-1.0f, 0.0f))) {
        tree_.clear();
        animation_.clear();
        canvas_.clearSelection();
        canvas_.syncLayout(tree_.root(), animation_.speed());
        setStatus("Árbol limpiado.", false);
    }

    ImGui::Spacing();
    ImGui::Separator();
    const ImVec4 msgColor = statusIsError_ ? ImVec4(0.95f, 0.33f, 0.33f, 1.0f)
                                           : ImVec4(0.25f, 0.82f, 0.58f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, msgColor);
    ImGui::TextWrapped("%s", statusMessage_.c_str());
    ImGui::PopStyleColor();

    ImGui::End();
}

void WindowManager::renderCanvasZone(float width, float height, const ImVec2& pos) {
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
    canvas_.render(tree_, animation_, getThemeColors(theme_), canvasPos, canvasSize);

    // Overlay superior izquierdo: metricas e inspeccion del nodo seleccionado
    const TreeMetrics metrics = tree_.metrics();
    ImGui::SetCursorScreenPos(ImVec2(canvasPos.x + 12.0f, canvasPos.y + 10.0f));
    ImGui::BeginGroup();
    if (metrics.hasKeys) {
        ImGui::Text("Nodos: %zu  |  Altura: %d  |  Estado: %s  |  Min: %d  |  Max: %d",
                    metrics.nodeCount,
                    metrics.height,
                    metrics.isBalanced ? "Balanceado" : "Desequilibrado",
                    metrics.minKey,
                    metrics.maxKey);
    } else {
        ImGui::Text("Nodos: 0  |  Altura: 0  |  Estado: Vacío");
    }

    if (canvas_.hasSelectedKey()) {
        SnapshotNode info;
        if (tree_.findNodeInfo(canvas_.selectedKey(), info)) {
            const std::string pStr = info.hasParent ? std::to_string(info.parentKey) : "-";
            const std::string lStr = info.hasLeft ? std::to_string(info.leftKey) : "-";
            const std::string rStr = info.hasRight ? std::to_string(info.rightKey) : "-";
            ImGui::Text("Inspección: Nodo %d  |  h=%d  |  FE=%d  |  Padre=%s  |  Izq=%s  |  Der=%s",
                        info.key,
                        info.height,
                        info.balanceFactor,
                        pStr.c_str(),
                        lStr.c_str(),
                        rStr.c_str());
        }
    }
    ImGui::EndGroup();

    // Boton flotante superior derecho: Centrar vista
    ImGui::SetCursorScreenPos(ImVec2(canvasPos.x + canvasSize.x - 125.0f, canvasPos.y + 10.0f));
    if (ImGui::Button("Centrar vista", ImVec2(112.0f, 0.0f))) {
        canvas_.centerView(canvasSize);
    }

    ImGui::End();
}

void WindowManager::renderPlayerBar(float width, float height, const ImVec2& pos) {
    const ImGuiWindowFlags fixedFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                        ImGuiWindowFlags_NoScrollbar;
    ImGui::SetNextWindowPos(pos);
    ImGui::SetNextWindowSize(ImVec2(width, height));
    ImGui::Begin("##PlayerBar", nullptr, fixedFlags);

    if (ImGui::Button("|<")) {
        animation_.jumpToStart();
    }
    ImGui::SameLine();
    if (ImGui::Button("<")) {
        animation_.stepBackward();
    }
    ImGui::SameLine();
    if (ImGui::Button(animation_.isPlaying() ? "Pausar" : "Reproducir", ImVec2(95.0f, 0.0f))) {
        animation_.togglePlayPause();
    }
    ImGui::SameLine();
    if (ImGui::Button(">")) {
        animation_.stepForward();
    }
    ImGui::SameLine();
    if (ImGui::Button(">|")) {
        animation_.jumpToEnd();
    }

    ImGui::SameLine(0.0f, 20.0f);
    ImGui::SetNextItemWidth(160.0f);
    float speed = animation_.speed();
    if (ImGui::SliderFloat("Velocidad", &speed, 0.25f, 4.0f, "%.2fx")) {
        animation_.setSpeed(speed);
    }

    const AnimationStep* step = animation_.currentStep();
    if (step != nullptr) {
        ImGui::SameLine(0.0f, 20.0f);
        ImGui::Text("[%s] Paso %zu/%zu: %s",
                    animation_.operationTitle().c_str(),
                    animation_.currentStepIndex() + 1,
                    animation_.totalSteps(),
                    step->message.c_str());

        const std::string seqText = formatIntArray(step->visitedSequence);
        const std::string frontierText = formatIntArray(step->frontier);
        ImGui::Text("Salida: %s    |    Cola / Pila: %s", seqText.c_str(), frontierText.c_str());
    } else {
        ImGui::TextDisabled("Sin traza activa. Ejecuta una inserción, recorrido o búsqueda.");
    }

    ImGui::End();
}

void WindowManager::renderModals(const ImVec2& canvasSize) {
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
        if (ImGui::Button(succLabel, ImVec2(360.0f, 0.0f))) {
            executeRemoveWithStrategy(pendingDeleteKey_,
                                      TwoChildDeletionStrategy::InOrderSuccessor);
            ImGui::CloseCurrentPopup();
        }

        char predLabel[96];
        std::snprintf(predLabel,
                      sizeof(predLabel),
                      "Mayor de los menores (Predecesor in-orden: %d)",
                      pendingPredecessor_);
        if (ImGui::Button(predLabel, ImVec2(360.0f, 0.0f))) {
            executeRemoveWithStrategy(pendingDeleteKey_,
                                      TwoChildDeletionStrategy::InOrderPredecessor);
            ImGui::CloseCurrentPopup();
        }

        if (ImGui::Button("Cancelar", ImVec2(360.0f, 0.0f))) {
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
        if (ImGui::Button("Balancear y activar AVL", ImVec2(200.0f, 0.0f))) {
            const OperationResult<bool> res = tree_.balanceManually();
            tree_.setMode(TreeMode::AutoAVL);
            animation_.loadTrace("Balanceo al activar AVL", res.trace, true);
            canvas_.syncLayout(tree_.root(), animation_.speed());
            canvas_.centerView(canvasSize);
            setStatus("Árbol balanceado y modo AVL activado.", false);
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancelar", ImVec2(120.0f, 0.0f))) {
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    if (openHelpModal_) {
        ImGui::OpenPopup("Ayuda — Arboris");
        openHelpModal_ = false;
    }
    if (ImGui::BeginPopupModal("Ayuda — Arboris", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Controles del lienzo 2D:");
        ImGui::BulletText("Arrastrar con clic izquierdo o derecho: mover cámara (pan).");
        ImGui::BulletText("Rueda del ratón: zoom centrado en el cursor.");
        ImGui::BulletText("Clic en un nodo: inspeccionar clave, altura, FE, padre e hijos.");
        ImGui::Spacing();
        ImGui::Text("Estados de nodo:");
        ImGui::BulletText("Ámbar (anillo pulsante): nodo en comparación / visita actual.");
        ImGui::BulletText("Esmeralda (doble anillo): nodo encontrado o recién insertado.");
        ImGui::BulletText("Cian (borde discontinuo): nodo en cola (BFS) o pila (DFS).");
        ImGui::BulletText("Índigo: nodo ya visitado.");
        ImGui::BulletText("Rojo (doble anillo): desequilibrio |FE| > 1 en modo ABB.");
        ImGui::BulletText("Violeta: pivote de rotación AVL (LL, RR, LR, RL).");
        ImGui::Spacing();
        if (ImGui::Button("Cerrar", ImVec2(140.0f, 0.0f))) {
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
