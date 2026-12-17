# Arquitectura de Software — Arboris

Este documento define la estructura técnica de **Arboris**, sus límites entre capas, los contratos de comunicación entre dominio e interfaz gráfica y las decisiones de arquitectura adoptadas.

---

## 1. Enfoque arquitectónico

**Arboris** aplica **Screaming Architecture** como principio organizador de alto nivel: las carpetas dentro de `src/` reflejan las capacidades del dominio (*Árboles, Layout, Validación, Persistencia, Visualización*), no los detalles técnicos de las librerías externas.

La capa gráfica (**Dear ImGui + GLFW + OpenGL3**) actúa únicamente como mecanismo de entrega (*Delivery Mechanism*). Ningún algoritmo de árbol ni cálculo de coordenadas depende de encabezados gráficos, lo que permite ejecutar pruebas unitarias de forma determinista y sin ventana.

### Matriz de patrones internos por módulo

| Módulo | Patrón combinado | Justificación |
| :--- | :--- | :--- |
| `TreeCore` | **Screaming + Vertical Slice + Event Driven** | Cada operación (insertar, eliminar, rotar, recorrer, buscar) es un flujo autocontenido que muta el estado y emite una traza de eventos `AnimationStep`. |
| `TreeLayout` | **Screaming + Función Pura** | Transforma una instantánea inmutable del árbol en coordenadas 2D `(x, y)` sin estado compartido ni dependencia de OpenGL. |
| `InputValidation` | **Screaming + MVC (Validador)** | Sanitiza texto de consola o cajas de texto antes de tocar el dominio y devuelve mensajes claros en español. |
| `Persistence` | **Screaming + Hexagonal / Repository** | Define puertos para guardar/cargar árboles (`.arboris` / JSON) y presets académicos sin acoplar el dominio al sistema de archivos. |
| `Visualization` | **Screaming + MVC / Renderizador Pasivo** | Consume instantáneas y trazas de animación para dibujar nodos/aristas con `ImDrawList` y capturar eventos del usuario. |
| `App` | **Composition Root** | Ensambla dependencias, interpreta argumentos CLI (`--debug`, `--theme`, `--help`), gestiona el ciclo de vida de GLFW/OpenGL y devuelve exit codes estándar. |

---

## 2. Diagrama de capas y regla de dependencias

La dependencia siempre apunta hacia adentro: la interfaz y el punto de entrada conocen al dominio, pero **`TreeCore` y `TreeLayout` jamás importan `imgui.h`, `GLFW/glfw3.h` ni encabezados de OpenGL**.

```mermaid
flowchart TB
    subgraph Delivery["Capa de Entrega y Arranque (GUI / CLI)"]
        App["App (Composition Root / CLI)"]
        Viz["Visualization (Dear ImGui + GLFW + OpenGL3)"]
    end

    subgraph Application["Capa de Aplicación y Adaptadores"]
        Val["InputValidation (Sanitización)"]
        Pers["Persistence (JSON / Presets)"]
    end

    subgraph Domain["Núcleo Puro (Sin dependencias GUI)"]
        Layout["TreeLayout (Coordenadas 2D)"]
        Core["TreeCore (ABB, AVL, Recorridos, BFS/DFS, Eventos)"]
    end

    App --> Viz
    App --> Core
    App --> Pers
    Viz --> Val
    Viz --> Layout
    Viz --> Core
    Viz --> Pers
    Layout --> Core
```

### Regla de targets en CMake

| Target CMake | Módulos incluidos | Dependencias permitidas |
| :--- | :--- | :--- |
| `arboris_core` | `TreeCore`, `InputValidation` | Solo biblioteca estándar C++17 |
| `arboris_layout` | `TreeLayout` | `arboris_core` |
| `arboris_persistence` | `Persistence` | `arboris_core` |
| `arboris` (ejecutable) | `Visualization`, `App` | `arboris_core`, `arboris_layout`, `arboris_persistence`, `glfw`, `imgui`, OpenGL |
| `arboris_tests` (ejecutable) | `tests/` | `arboris_core`, `arboris_layout`, `arboris_persistence`, `GTest::gtest_main` |

---

## 3. Estructura completa de carpetas

```text
Arboris/
├── CMakeLists.txt
├── CMakePresets.json
├── Arboris.cbp
├── .vscode/                    # Configuracion lista para VS Code (F5, tareas y extensiones)
├── README.md
├── ARCHITECTURE.md
├── CONTRIBUTING.md
├── CHANGELOG.md
├── docs/
│   ├── REQUIREMENTS.md
│   ├── ALGORITHMS_AND_COMPLEXITY.md
│   ├── UI_UX_DESIGN.md
│   ├── IDE_SETUP_GUIDE.md
│   ├── DEVELOPMENT_STANDARDS.md
│   └── TESTING_STRATEGY.md
├── src/
│   ├── TreeCore/
│   │   ├── Structures/         # Implementaciones manuales: DynamicArray<T>, LinkedQueue<T>, LinkedStack<T>
│   │   ├── Nodes/              # BinaryNode, métricas de altura y FE
│   │   ├── BinarySearchTree/   # Inserción, eliminación (3 casos), búsqueda BST, métricas, ruta y LCA
│   │   ├── Balancing/          # Rotaciones LL, RR, LR, RL y balanceo manual O(n)
│   │   ├── Traversals/         # Pre-orden, In-orden, Post-orden
│   │   ├── GraphSearch/        # Búsqueda por Anchura (BFS) y Profundidad (DFS)
│   │   ├── History/            # Historial Deshacer/Rehacer con LinkedStack<T>
│   │   └── Events/             # AnimationStep, OperationTrace, OperationResult
│   ├── TreeLayout/             # Cálculo de posiciones 2D sin superposición
│   ├── InputValidation/        # Parseo de enteros, listas y límites de rango
│   ├── Persistence/            # Carga/guardado .arboris, exportación SVG y presets académicos
│   ├── Visualization/          # Paneles Dear ImGui, temas, canvas 2D, iconos y pseudocódigo
│   └── App/                    # main.cpp, parseo CLI (--debug, --help) y comandos rápidos Ctrl+K
├── tests/
│   ├── App/                    # Pruebas de CLI y paleta de comandos rápidos
│   ├── TreeCore/               # Pruebas unitarias ABB, AVL, historial, recorridos y BFS/DFS
│   ├── TreeLayout/             # Pruebas de no-solapamiento y bounds 2D
│   ├── Persistence/            # Pruebas de guardado/carga .arboris, presets y SVG
│   └── InputValidation/        # Pruebas de sanitización y errores en español
└── third_party/                # Opcional: copias locales para compilación offline
```

---

## 4. Ciclo de vida de una operación (Flujo de datos)

Cada acción del usuario sigue un flujo unidireccional para que la interfaz nunca modifique punteros del árbol directamente:

```mermaid
sequenceDiagram
    participant U as Usuario
    participant V as Visualization
    participant IV as InputValidation
    participant TC as TreeCore
    participant TL as TreeLayout

    U->>V: Ingresa valor y pulsa "Insertar"
    V->>IV: parseInteger(inputText)
    alt Entrada inválida o fuera de rango
        IV-->>V: Error claro en español
        V-->>U: Muestra aviso en UI sin modificar el árbol
    else Entrada válida (ej. 42)
        IV-->>V: int32_t(42)
        V->>TC: insert(42)
        TC->>TC: Ejecuta inserción (+ rotaciones si modo AVL)
        TC-->>V: OperationTrace (pasos de animación + snapshot)
        V->>TL: computeLayout(snapshot)
        TL-->>V: Mapa de coordenadas 2D objetivo
        V-->>U: Interpola posiciones y anima paso a paso en ImDrawList
    end
```

---

## 5. Contratos de dominio en C++17

Los siguientes tipos ilustran los contratos entre `TreeCore`, `TreeLayout` y `Visualization` (ubicados conceptualmente en el namespace `arboris`):

```cpp
namespace arboris {

enum class TreeMode {
    StandardBST,
    AutoAVL
};

enum class StepKind {
    VisitNode,
    CompareKey,
    InsertNode,
    MarkForRemoval,
    RotateLL,
    RotateRR,
    RotateLR,
    RotateRL,
    EnqueueBFS,
    PushDFS,
    HighlightFound,
    ReportImbalance
};

struct AnimationStep {
    StepKind kind;
    int primaryKey;
    int secondaryKey = 0;       // Nodo auxiliar (ej. pivote o reemplazo)
    std::string message;        // Explicación breve en español para la barra de estado
    DynamicArray<int> frontier; // Estado actual de cola (BFS) o pila (DFS)
};

struct TreeMetrics {
    std::size_t nodeCount = 0;
    int height = 0;
    bool isBalanced = true;
    int minKey = 0;
    int maxKey = 0;
};

struct BinaryNode {
    int key = 0;
    int height = 1;
    BinaryNode* left = nullptr;
    BinaryNode* right = nullptr;
};

template <typename T>
struct OperationResult {
    bool ok = false;
    T value{};
    std::string errorMessage;   // Mensaje legible en español si ok == false
    DynamicArray<AnimationStep> trace;
};

} // namespace arboris
```

---

## 6. Registro de Decisiones de Arquitectura (ADRs)

### ADR-001: C++17 y CMake como base multiplataforma
- **Decisión**: Usar C++17 y CMake `>= 3.20`.
- **Motivo**: C++17 ofrece plantillas limpias, `constexpr`, `enum class` y soporte maduro en GCC (MinGW-w64), Clang y MSVC. CMake evita mantener archivos de proyecto divergentes para cada sistema operativo.

### ADR-002: Dear ImGui + GLFW + OpenGL3 para la interfaz gráfica
- **Decisión**: Usar Dear ImGui (`v1.92.5`) sobre GLFW (`3.4`) y OpenGL 3.2+, dibujando el árbol mediante `ImDrawList`.
- **Motivo**: Permite paneles modernos con tema oscuro/claro, compila en segundos vía `FetchContent` o paquetes MSYS2/Linux y no exige instalar frameworks de varios gigabytes ni cargadores OpenGL adicionales gracias a `imgui_impl_opengl3_loader.h`.

### ADR-003: Separación estricta de `arboris_core` y `arboris_layout`
- **Decisión**: Aislar el dominio del árbol y el algoritmo de posicionamiento en librerías estáticas sin dependencias gráficas.
- **Motivo**: Hace posible ejecutar pruebas automatizadas en terminal (`ctest`) y en integración continua sin requerir servidor gráfico X11/Wayland ni GPU.

### ADR-004: Modo dual (ABB + AVL) con trazas de animación desacopladas
- **Decisión**: Soportar modo ABB estándar (con balanceo manual bajo demanda) y modo AVL automático, emitiendo una lista ordenada de `AnimationStep` por cada operación.
- **Motivo**: En contexto académico, el estudiante necesita observar primero cómo un ABB degenera sin balanceo y luego comparar cómo las rotaciones AVL mantienen la altura logarítmica.

### ADR-005: Compatibilidad con Code::Blocks ante la deprecación del generador en CMake 3.27+
- **Decisión**: Proveer `Arboris.cbp` configurado como *Custom Makefile* que delega en `cmake --build build`, además de documentar la compilación nativa directa con MSYS2.
- **Motivo**: CMake 3.27+ deprecó el generador `CodeBlocks - MinGW Makefiles`. Usar *Custom Makefile* garantiza compatibilidad con versiones actuales de CMake y Code::Blocks sin duplicar reglas de compilación.

### ADR-006: Implementación 100% manual de estructuras de datos (cero contenedores STL ni librerías de grafos)
- **Decisión**: Prohibir el uso de `<vector>`, `<queue>`, `<stack>`, `<list>`, `<deque>`, `<set>`, `<map>`, `<unordered_map>`, `<algorithm>` y cualquier librería especializada de árboles o grafos en `TreeCore`, `TreeLayout` e `InputValidation`.
- **Motivo**: Cumplir el requisito académico de construir todas las estructuras desde cero (`BinaryNode`, `DynamicArray<T>`, `LinkedQueue<T>`, `LinkedStack<T>`) con encapsulación RAII propia (Regla de los 5: destructor, constructor/asignación por copia y por movimiento) para garantizar cero fugas de memoria sin depender de contenedores prefabricados.
