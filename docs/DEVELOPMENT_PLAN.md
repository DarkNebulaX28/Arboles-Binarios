# Plan de Desarrollo — Arboris (Sprint Lunes 07/12 – Jueves 10/12/2026)

Planificación operativa de 4 días para la implementación, pruebas y entrega de **Arboris** en la **Universidad de las Fuerzas Armadas ESPE**.

| Campo | Detalle |
| :--- | :--- |
| **Universidad** | Universidad de las Fuerzas Armadas ESPE |
| **Asignatura** | Estructuras de Datos |
| **Docente** | Ingeniera Mayra Alvarez |
| **Integrantes** | Anthony Aimacaña, Ronald Tipan, Lenin Tipantiza |
| **Ventana de desarrollo** | Lunes 07/12/2026 — Jueves 10/12/2026 (4 días) |

---

## 1. Cronograma general

```mermaid
flowchart LR
    D1["Día 1: Lunes 07/12<br/>Build, Estructuras Manuales y ABB"] --> D2["Día 2: Martes 08/12<br/>AVL, Recorridos, BFS/DFS y Layout 2D"]
    D2 --> D3["Día 3: Miércoles 09/12<br/>GUI Dear ImGui, Animaciones y Presets"]
    D3 --> D4["Día 4: Jueves 10/12<br/>Code::Blocks, QA Final y Entrega"]
```

---

## 2. Distribución sugerida de responsabilidades

La división respeta los límites de **Screaming Architecture** en `src/` para que el equipo trabaje en paralelo sin conflictos de fusión (*merge*). El equipo puede rotar tareas si lo considera conveniente.

| Integrante | Módulos principales | Responsabilidades clave |
| :--- | :--- | :--- |
| **Anthony Aimacaña** | `CMakeLists.txt`, `Arboris.cbp`, `TreeCore/Structures`, `TreeCore/Nodes`, `App/` | Configuración multi-IDE, `DynamicArray<T>`, `LinkedQueue<T>`, `LinkedStack<T>`, `BinaryNode`, CLI (`--help`, `--debug`, exit codes) e integración de ramas. |
| **Ronald Tipan** | `TreeCore/BinarySearchTree`, `TreeCore/Balancing`, `TreeCore/Traversals`, `TreeCore/GraphSearch`, `InputValidation` | Inserción/eliminación ABB (3 casos), rotaciones AVL (`LL`, `RR`, `LR`, `RL`), balanceo manual $O(n)$, Pre/In/Post-orden, BFS, DFS, sanitización y pruebas `TC-01`–`TC-27`. |
| **Lenin Tipantiza** | `TreeLayout`, `Visualization`, `Persistence` | Algoritmo 2D sin superposición, ventana GLFW/OpenGL3, paneles Dear ImGui, temas Oscuro/Claro, animaciones `easeOutCubic`, reproductor paso a paso y presets académicos. |

---

## 3. Planificación día por día

### Día 1 — Lunes 07/12/2026: Fundamentos, Build y Núcleo ABB

- **Ramas sugeridas**: `feature/build-y-estructuras-manuales`, `feature/abb-basico`
- **Tareas**:
  1. Configurar `CMakeLists.txt` (`FetchContent` + opción `-DARBORIS_OFFLINE=ON`) y `Arboris.cbp` (*Custom Makefile*) verificando compilación en Windows (MSYS2 UCRT64) y Code::Blocks.
  2. Implementar a mano en `TreeCore/Structures`: `DynamicArray<T>`, `LinkedQueue<T>` y `LinkedStack<T>` aplicando la Regla de los 5 (destructor, copia profunda y movimiento).
  3. Implementar `BinaryNode`, cálculo de altura y `FE = altura(izq) - altura(der)`.
  4. Implementar inserción, rechazo de duplicados, búsqueda binaria y eliminación (3 casos: hoja, un hijo, dos hijos por sucesor in-orden) en `TreeCore/BinarySearchTree`.
  5. Implementar `InputValidation` (enteros individuales y lotes) y las primeras pruebas unitarias (`TC-01`–`TC-06`, `TC-21`–`TC-22`, `TC-25`–`TC-27`).
- **Criterio de cierre (*Daily Gate 1*)**: `arboris_core` compila sin warnings (`-Wall -Wextra -Wpedantic`) y las pruebas base de estructuras manuales y ABB pasan en `ctest`.

---

### Día 2 — Martes 08/12/2026: Balanceo AVL, Recorridos, BFS/DFS y Layout 2D

- **Ramas sugeridas**: `feature/balanceo-avl-y-manual`, `feature/recorridos-bfs-dfs`, `feature/tree-layout-2d`
- **Tareas**:
  1. Implementar rotaciones AVL (`LL`, `RR`, `LR`, `RL`) con actualización de alturas y rebalanceo en inserción y eliminación.
  2. Implementar modo dual (`StandardBST` / `AutoAVL`) y balanceo manual en $O(n)$ mediante reconstrucción In-orden sobre `DynamicArray<int>`.
  3. Implementar recorridos **Pre-orden**, **In-orden** y **Post-orden** en `TreeCore/Traversals`.
  4. Implementar **BFS** (con `LinkedQueue`) y **DFS** (con `LinkedStack`) en `TreeCore/GraphSearch`, emitiendo trazas completas de `AnimationStep` (incluyendo estado de frontera).
  5. Implementar `TreeLayout` (pasada In-orden horizontal + profundidad vertical en $O(n)$ sin superposición).
  6. Completar la batería completa de pruebas `TC-01`–`TC-27` (incluyendo carga aleatoria de 1,000 operaciones `TC-12` y pruebas de layout `TC-23`–`TC-24`).
- **Criterio de cierre (*Daily Gate 2*)**: `ctest` pasa **27/27** pruebas en verde y una revisión confirma cero inclusiones de `<vector>`, `<queue>`, `<stack>`, `<set>`, `<map>` o `<algorithm>` en `TreeCore`, `TreeLayout` e `InputValidation`.

---

### Día 3 — Miércoles 09/12/2026: Interfaz Gráfica Moderna, Animaciones y Presets

- **Ramas sugeridas**: `feature/gui-imgui-canvas`, `feature/animaciones-y-presets`
- **Tareas**:
  1. Levantar ventana **GLFW + OpenGL3 + Dear ImGui** en `Visualization` con barras superior, lateral e inferior según [docs/UI_UX_DESIGN.md](UI_UX_DESIGN.md).
  2. Implementar lienzo 2D con `ImDrawList`: dibujo de nodos (clave, `h`, `FE`), aristas, paneo con arrastre, zoom centrado en el cursor, botón **Centrar vista** e inspección de nodo.
  3. Integrar paletas **Tema Oscuro / Tema Claro** y semántica visual por estado (normal, comparando, encontrado, en cola/pila, visitado, desequilibrado `|FE| > 1`, pivote de rotación, marcado para eliminar).
  4. Conectar reproductor de animaciones (`easeOutCubic`, reproducción/pausa, paso anterior/siguiente, velocidad `0.25x`–`4.0x`, secuencia y frontera BFS/DFS en vivo).
  5. Implementar `Persistence` (presets académicos y guardado/carga `.arboris`) y `App/` (argumentos CLI `--help`, `--version`, `--debug`, `--theme`, códigos de salida `0`–`3`).
- **Criterio de cierre (*Daily Gate 3*)**: aplicación gráfica ejecutable y fluida (`>= 60 FPS`) con todas las operaciones funcionales desde la UI.

---

### Día 4 — Jueves 10/12/2026: Integración Final, Validación en Code::Blocks y Entrega

- **Ramas sugeridas**: `bugfix/ajustes-finales`, `docs/cierre-v1`
- **Tareas**:
  1. Ejecutar el protocolo manual completo de [docs/TESTING_STRATEGY.md](TESTING_STRATEGY.md): `UI-01` a `UI-04`, `CLI-01` y `IDE-01`.
  2. Verificar apertura, compilación (`F9`) y ejecución limpia en **Code::Blocks** (`Arboris.cbp`) y en un segundo IDE moderno (VS Code / CLion).
  3. Corregir cualquier detalle visual, mensaje de error en español o ajuste de cámara en presets.
  4. Actualizar [CHANGELOG.md](../CHANGELOG.md) con la versión de entrega (`v1.0.0`), hacer merge final a `main` y crear el tag `v1.0.0`.
  5. Preparar guion de demostración en vivo (inserción por lote, desequilibrio ABB vs rotación `LR` en AVL, eliminación de raíz con 2 hijos, recorridos, BFS/DFS) para la **Ingeniera Mayra Alvarez**.
- **Criterio de cierre (*Daily Gate 4 — Entrega*)**: repositorio `main` limpio, `27/27` pruebas pasando, binario compilando sin errores en Code::Blocks y demo validada por los 3 integrantes.

---

## 4. Priorización (MoSCoW) y gestión de riesgos

| Prioridad | Alcance | Acción ante imprevistos |
| :--- | :--- | :--- |
| **Must (Obligatorio)** | Estructuras 100% a mano, ABB, AVL (`LL`/`RR`/`LR`/`RL`), balanceo manual, Pre/In/Post-orden, BFS, DFS, GUI Dear ImGui moderna, compilación en Code::Blocks | No negociable; se protege el tiempo del Día 1 y Día 2 antes de avanzar a extras de UI. |
| **Should (Recomendado)** | Reproductor paso a paso con velocidad, tema Oscuro/Claro, presets académicos | Si el Día 3 se retrasa, priorizar reproducción automática y tema oscuro primero. |
| **Could (Opcional)** | Guardado/carga de archivos `.arboris` en disco y selección directa por clic en lienzo | Puede posponerse sin afectar la evaluación central de estructuras de datos. |

---

## 5. Checklist final de entrega (Jueves 10/12/2026)

- [ ] `ctest --test-dir build --output-on-failure` pasa al 100% (`TC-01` a `TC-27`).
- [ ] Auditoría de código confirma cero contenedores STL y cero librerías de grafos en `TreeCore`, `TreeLayout` e `InputValidation`.
- [ ] El proyecto abre, compila y ejecuta en **Code::Blocks** (`Arboris.cbp`) y mediante `cmake --build build`.
- [ ] Todas las operaciones solicitadas (inserción, eliminación, balanceo, recorridos Pre/In/Post-orden, búsqueda por anchura y profundidad) son visibles en la interfaz gráfica.
- [ ] Todos los cambios están integrados en `main` con mensajes *Conventional Commits* en español y subidos a GitHub.
