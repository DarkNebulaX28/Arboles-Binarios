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

## 3. Planificación día por día (por integrante)

### Día 1 — Lunes 07/12/2026: Fundamentos, Build, Estructuras Manuales y Base Visual

#### Anthony Aimacaña (`feature/anthony-build-estructuras`)
- [ ] Configurar `CMakeLists.txt` (`FetchContent` + opción `-DARBORIS_OFFLINE=ON`) y `Arboris.cbp` (*Custom Makefile*) verificando compilación en Windows (MSYS2 UCRT64) y Code::Blocks.
- [ ] Implementar a mano en `TreeCore/Structures`: `DynamicArray<T>`, `LinkedQueue<T>` y `LinkedStack<T>` aplicando la Regla de los 5 (destructor, copia profunda y movimiento).
- [ ] Implementar `BinaryNode`, cálculo de altura y `FE = altura(izq) - altura(der)` en `TreeCore/Nodes`.
- [ ] Escribir y validar las pruebas unitarias `TC-25`–`TC-27`.

#### Ronald Tipan (`feature/ronald-abb-validacion`)
- [ ] Implementar `InputValidation` (enteros individuales, lotes separados por comas/espacios, rango `-999999` a `999999` y mensajes de error en español).
- [ ] Implementar inserción, rechazo de duplicados, búsqueda binaria y eliminación (3 casos: hoja, un hijo, dos hijos por sucesor in-orden) en `TreeCore/BinarySearchTree`.
- [ ] Escribir y validar las pruebas unitarias `TC-01`–`TC-06` y `TC-21`–`TC-22`.

#### Lenin Tipantiza (`feature/lenin-layout-ventana-base`)
- [ ] Implementar el algoritmo base de `TreeLayout` (pasada In-orden horizontal + profundidad vertical en $O(n)$ sin superposición) y las pruebas `TC-23`–`TC-24`.
- [ ] Levantar el esqueleto de ventana **GLFW + OpenGL3 + Dear ImGui** en `Visualization` con barras superior, lateral e inferior según [docs/UI_UX_DESIGN.md](UI_UX_DESIGN.md).

- **Criterio de cierre (*Daily Gate 1*)**: `arboris_core` y `arboris_layout` compilan sin warnings (`-Wall -Wextra -Wpedantic`), pasan las pruebas base en `ctest` y la ventana vacía de Dear ImGui abre correctamente.

---

### Día 2 — Martes 08/12/2026: Balanceo AVL, Recorridos, BFS/DFS, Eventos y Lienzo 2D

#### Anthony Aimacaña (`feature/anthony-eventos-app`)
- [ ] Implementar `TreeCore/Events` (`AnimationStep`, `OperationTrace`, `OperationResult<T>`, `TreeMetrics`, `TreeSnapshot`).
- [ ] Implementar `src/App/` (argumentos CLI `--help`, `--version`, `--debug`, `--verbose`, `--theme`, logger y códigos de salida `0`–`3`).
- [ ] Revisar e integrar las ramas del Día 1 en `main`.

#### Ronald Tipan (`feature/ronald-avl-recorridos-busquedas`)
- [ ] Implementar rotaciones AVL (`LL`, `RR`, `LR`, `RL`) con actualización de alturas y rebalanceo en inserción y eliminación.
- [ ] Implementar modo dual (`StandardBST` / `AutoAVL`) y balanceo manual en $O(n)$ mediante reconstrucción In-orden sobre `DynamicArray<int>`.
- [ ] Implementar recorridos **Pre-orden**, **In-orden** y **Post-orden** en `TreeCore/Traversals`, y **BFS** (con `LinkedQueue`) y **DFS** (con `LinkedStack`) en `TreeCore/GraphSearch` emitiendo `AnimationStep` con estado de frontera.
- [ ] Completar las pruebas unitarias `TC-07`–`TC-20` (incluyendo prueba de estrés AVL `TC-12` de 1,000 operaciones).

#### Lenin Tipantiza (`feature/lenin-canvas-temas`)
- [ ] Implementar el lienzo 2D interactivo en `ImDrawList`: dibujo de nodos (clave, `h`, `FE`), aristas, paneo con arrastre, zoom centrado en el cursor y botón **Centrar vista**.
- [ ] Integrar paletas **Tema Oscuro / Tema Claro** y semántica visual por estado (normal, comparando, encontrado, en cola/pila, visitado, desequilibrado `|FE| > 1`, pivote de rotación, marcado para eliminar).

- **Criterio de cierre (*Daily Gate 2*)**: `ctest` pasa **27/27** pruebas en verde, una auditoría confirma cero inclusiones de `<vector>`, `<queue>`, `<stack>`, `<set>`, `<map>` o `<algorithm>` en el dominio, y el lienzo renderiza árboles estáticos con pan/zoom.

---

### Día 3 — Miércoles 09/12/2026: Integración Completa, Animaciones y Presets

#### Anthony Aimacaña (`feature/anthony-integracion-gui-core`)
- [ ] Conectar `App`, `Visualization`, `TreeCore` y `TreeLayout` manteniendo desacoplamiento total del dominio respecto a Dear ImGui/GLFW.
- [ ] Enlazar controles de operaciones en UI (insertar, lote, eliminar, buscar binaria/BFS/DFS, recorridos, balancear, limpiar) y verificar build sin warnings + `ctest` 27/27.

#### Ronald Tipan (`feature/ronald-presets-auditoria`)
- [ ] Implementar presets académicos (árbol degenerado, casos `LL`/`RR`/`LR`/`RL`, árbol completo) y generador aleatorio sin duplicados.
- [ ] Ejecutar auditoría de memoria / Regla de los 5 (idealmente con `-fsanitize=address,undefined`) y validar todos los casos borde y mensajes de error en español desde la UI.

#### Lenin Tipantiza (`feature/lenin-animaciones-persistencia`)
- [ ] Implementar interpolación `easeOutCubic` y reproductor paso a paso (reproducir/pausar, paso anterior/siguiente, ir al final, velocidad `0.25x`–`4.0x`, secuencia y frontera BFS/DFS en vivo).
- [ ] Implementar inspección de nodo en lienzo, panel de métricas en tiempo real y guardado/carga `.arboris` en `Persistence`.

- **Criterio de cierre (*Daily Gate 3*)**: aplicación gráfica completa ejecutable y fluida (`>= 60 FPS`) con todas las operaciones, animaciones y presets funcionando en vivo.

---

### Día 4 — Jueves 10/12/2026: QA Final, Validación en Code::Blocks y Entrega

#### Anthony Aimacaña (`docs/cierre-v1`)
- [ ] Validar `IDE-01` abriendo `Arboris.cbp` en **Code::Blocks** (`F9`) y en un segundo IDE moderno (VS Code / CLion), además de `CLI-01`.
- [ ] Actualizar [CHANGELOG.md](../CHANGELOG.md) a `v1.0.0`, realizar merge final a `main` y crear el tag `v1.0.0`.

#### Ronald Tipan (`bugfix/qa-algoritmos`)
- [ ] Ejecutar auditoría final de `RNF-07` (cero contenedores STL y cero librerías de grafos en dominio) y corrida completa `ctest --test-dir build --output-on-failure` (`TC-01`–`TC-27`).
- [ ] Preparar casos de demostración técnica de algoritmos (rotaciones `LL`/`RR`/`LR`/`RL`, eliminación de raíz con 2 hijos, BFS/DFS y balanceo manual).

#### Lenin Tipantiza (`bugfix/qa-interfaz`)
- [ ] Ejecutar el protocolo manual `UI-01`–`UI-04` de [docs/TESTING_STRATEGY.md](TESTING_STRATEGY.md) (60 FPS, pan/zoom, animaciones, temas Oscuro/Claro, presets y mensajes en español).
- [ ] Aplicar ajustes visuales finales y coordinar el guion de demostración en vivo para la **Ingeniera Mayra Alvarez**.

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
