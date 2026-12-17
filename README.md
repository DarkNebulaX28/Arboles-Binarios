<div align="center">

<img src="docs/assets/arboris-logo.svg" alt="Arboris Logo" width="116" height="116" />

# Arboris

**Visualizador interactivo de árboles binarios de búsqueda (ABB) y autobalanceados (AVL) en C++17 con renderizado vectorial OpenGL3**

<p>
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus&logoColor=white" alt="C++17" />
  <img src="https://img.shields.io/badge/CMake-3.20%2B-064F8C?style=flat-square&logo=cmake&logoColor=white" alt="CMake 3.20+" />
  <img src="https://img.shields.io/badge/Dear%20ImGui-v1.92.5-2563EB?style=flat-square" alt="Dear ImGui v1.92.5" />
  <img src="https://img.shields.io/badge/GLFW-3.4-1E293B?style=flat-square" alt="GLFW 3.4" />
  <img src="https://img.shields.io/badge/OpenGL-3.2%2B-5586A4?style=flat-square&logo=opengl&logoColor=white" alt="OpenGL 3.2+" />
  <img src="https://img.shields.io/badge/Code%3A%3ABlocks-Ready-10B981?style=flat-square" alt="Code::Blocks Ready" />
  <img src="https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20macOS-475569?style=flat-square" alt="Plataformas" />
  <img src="https://img.shields.io/badge/Tests-GoogleTest%20v1.18.0-F59E0B?style=flat-square" alt="GoogleTest" />
  <img src="https://img.shields.io/badge/Estructuras-100%25%20a%20mano%20(Sin%20STL)-7C3AED?style=flat-square" alt="Estructuras 100% a mano" />
</p>

<p>
  <a href="#características">Características</a> &middot;
  <a href="#arquitectura">Arquitectura</a> &middot;
  <a href="#inicio-rápido">Inicio Rápido</a> &middot;
  <a href="#compatibilidad-con-codeblocks-e-ides">Code::Blocks e IDEs</a> &middot;
  <a href="#centro-de-documentación">Documentación</a> &middot;
  <a href="#pruebas-automatizadas">Pruebas</a>
</p>

</div>

---

## Descripción general

**Arboris** es una aplicación de escritorio multiplataforma diseñada para construir, inspeccionar, balancear y animar árboles binarios en tiempo real. Su núcleo algorítmico (`arboris_core`) y motor de posicionamiento (`arboris_layout`) implementan **desde cero** todas las estructuras de datos (`BinaryNode`, `DynamicArray<T>`, `LinkedQueue<T>`, `LinkedStack<T>`) sin utilizar `std::vector`, `std::queue`, `std::stack` ni librerías externas de árboles o grafos. Además, permanecen completamente desacoplados de la capa gráfica (**Dear ImGui + GLFW + OpenGL3**), lo que garantiza pruebas unitarias sin entorno gráfico y portabilidad directa entre **Code::Blocks** y cualquier IDE moderno basado en **CMake**.

---

## Características

| Área | Capacidad | Comportamiento y garantía técnica |
| :--- | :--- | :--- |
| **Inserción y validación** | Individual y por lotes | Acepta enteros individuales o secuencias (`50, 25, 75, 10`) en el rango `-999999` a `999999`. Rechaza claves duplicadas con aviso en español, `Toast` de error y onda visual sobre el nodo existente. |
| **Eliminación completa** | 3 casos clásicos + elección | Soporta nodos hoja, nodos con un hijo y nodos con dos hijos permitiendo elegir entre **menor de los mayores (sucesor in-orden)** o **mayor de los menores (predecesor in-orden)** con animación verificable. |
| **Balanceo dual ABB / AVL** | Automático + Manual | **Modo AVL (predeterminado)**: ejecuta rotaciones `LL`, `RR`, `LR` y `RL` automáticamente. **Modo ABB**: muestra `FE = altura(izq) - altura(der)`, alerta desequilibrios (`\|FE\| > 1`), permite balanceo manual `O(n)` y comparación dividida **ABB vs AVL**. |
| **Recorridos sistemáticos** | Pre, In y Post-orden | Ilumina cada nodo siguiendo `Raíz -> Izq -> Der`, `Izq -> Raíz -> Der` y `Izq -> Der -> Raíz`, mostrando la secuencia resultante en vivo y pseudocódigo sincronizado. |
| **Búsquedas en grafo y ABB** | Binaria, BFS y DFS | **Búsqueda Binaria** descarta subárboles; **BFS** exhibe la cola propia `LinkedQueue` por nivel; **DFS** muestra la pila propia `LinkedStack`. Si no existe la clave o ocurre algún fallo, emite notificación de error (`NotFound` + `Toast` rojo). |
| **Lienzo 2D y rendimiento** | Interactivo y eficiente | Pan, zoom centrado en el cursor, autoajuste, tema **Oscuro / Claro**, menú contextual con clic derecho, ruta y LCA, *viewport culling*, métricas en una sola pasada y bucle inteligente en reposo. |
| **Persistencia y utilidades** | Presets, SVG y archivos | Presets académicos, generador aleatorio sin duplicados, guardado/carga `.arboris`, exportación vectorial `.svg`, Deshacer/Rehacer (`LinkedStack`), comparador ABB vs AVL, LCA, menú contextual y paleta `Ctrl+K`. |

---

## Arquitectura

El proyecto adopta **Screaming Architecture** combinada con **Arquitectura Hexagonal** y **Vertical Slice**: los directorios en `src/` expresan capacidades del dominio (`TreeCore`, `TreeLayout`, `InputValidation`, `Persistence`, `Visualization`, `App`) y la regla de dependencia prohíbe que `TreeCore` o `TreeLayout` importen encabezados de Dear ImGui, GLFW u OpenGL.

```mermaid
flowchart LR
    U["Usuario (UI / CLI)"] --> IV["InputValidation"]
    IV --> TC["TreeCore (ABB, AVL, Recorridos, BFS/DFS)"]
    TC --> TL["TreeLayout (Coordenadas 2D O(n))"]
    TC --> V["Visualization (Dear ImGui + OpenGL3)"]
    TL --> V
```

Consulta los contratos de dominio en C++17, la matriz de targets CMake y los Registros de Decisiones de Arquitectura (ADRs) en [ARCHITECTURE.md](ARCHITECTURE.md).

---

## Stack tecnológico y dependencias

| Componente | Versión | Rol | Justificación |
| :--- | :--- | :--- | :--- |
| **C++** | C++17 | Lenguaje base | Implementación manual de nodos y estructuras propias (`DynamicArray<T>`, `LinkedQueue<T>`, `LinkedStack<T>`) con gestión de memoria RAII (Regla de los 5), sin contenedores STL ni librerías de árboles/grafos en el dominio. |
| **CMake** | `>= 3.20` | Build system | Orquestación multiplataforma unificada para terminal, Code::Blocks e IDEs modernos. |
| **GLFW** | `3.4` | Ventana, OpenGL e inputs | Abstracción ligera en C para Windows, Linux y macOS sin acoplarse a Win32 ni X11. |
| **Dear ImGui** | `v1.92.5` | UI moderna y dibujo 2D | Paneles responsivos, temas Oscuro/Claro y primitivas `ImDrawList` con cargador OpenGL integrado (`imgui_impl_opengl3_loader.h`), sin requerir GLAD ni GLEW. |
| **GoogleTest** | `v1.18.0` | Pruebas unitarias | Enlazado únicamente en el target `arboris_tests` (`-DARBORIS_BUILD_TESTS=ON`), sin impacto en el binario final. |

> [!NOTE]
> **Estructuras 100% implementadas a mano:** `Dear ImGui + GLFW + OpenGL3` se utilizan únicamente en `src/Visualization/` para dibujar la interfaz gráfica moderna. Toda la lógica de árboles, colas, pilas, arreglos dinámicos, recorridos y búsquedas en `src/TreeCore/`, `src/TreeLayout/` y `src/InputValidation/` está escrita a mano sin `<vector>`, `<queue>`, `<stack>`, `<set>`, `<map>` ni librerías de grafos.

> [!TIP]
> **Resolución automática de dependencias:** `CMakeLists.txt` descarga **GLFW**, **Dear ImGui** y **GoogleTest** automáticamente con `FetchContent` en la primera configuración. Si compilas sin conexión a internet o prefieres usar librerías del sistema, consulta la configuración `-DARBORIS_OFFLINE=ON` en [docs/IDE_SETUP_GUIDE.md](docs/IDE_SETUP_GUIDE.md).

---

## Inicio rápido

Si ya cuentas con un compilador C++17 (`g++`, `clang++` o MSVC), **CMake >= 3.20** y **Git**:

```bash
git clone https://github.com/DarkNebulaX28/Arboles-Binarios.git
cd Arboles-Binarios
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Ejecuta el binario resultante:

```bash
# Windows
.\build\arboris.exe

# Linux / macOS
./build/arboris
```

### Instalación de requisitos por sistema operativo

<details>
<summary><strong>Windows — MSYS2 UCRT64 (Recomendado para Code::Blocks y terminal)</strong></summary>

1. Descarga e instala **MSYS2** desde [msys2.org](https://www.msys2.org/) en la ruta predeterminada (`C:\msys64`).
2. Abre la terminal **MSYS2 UCRT64** y actualiza la base de paquetes:
   ```bash
   pacman -Syu
   ```
3. Instala GCC, CMake, Ninja, Make, Git y GLFW (útil también para compilación offline):
   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-make mingw-w64-ucrt-x86_64-glfw git
   ```
4. Agrega `C:\msys64\ucrt64\bin` a la variable de entorno `PATH` de Windows.
5. Verifica en una nueva ventana de PowerShell:
   ```powershell
   g++ --version
   cmake --version
   mingw32-make --version
   ```
6. Para configurar con MinGW desde PowerShell:
   ```powershell
   cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
   cmake --build build --parallel
   ```

</details>

<details>
<summary><strong>Linux — Ubuntu / Debian, Fedora y Arch Linux</strong></summary>

- **Ubuntu / Debian**:
  ```bash
  sudo apt update
  sudo apt install -y build-essential cmake ninja-build git libgl1-mesa-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libglfw3-dev
  ```
- **Fedora**:
  ```bash
  sudo dnf install -y gcc-c++ cmake ninja-build git mesa-libGL-devel libX11-devel libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel glfw-devel
  ```
- **Arch Linux**:
  ```bash
  sudo pacman -S --needed base-devel cmake ninja git mesa libx11 libxrandr libxinerama libxcursor libxi glfw
  ```

</details>

<details>
<summary><strong>macOS — Xcode Command Line Tools y Homebrew</strong></summary>

1. Instala las herramientas de compilación de Apple:
   ```bash
   xcode-select --install
   ```
2. Instala CMake, Ninja y GLFW mediante Homebrew:
   ```bash
   brew install cmake ninja glfw
   ```

</details>

<details>
<summary><strong>Compilación offline (sin acceso a internet durante el build)</strong></summary>

1. Instala **GLFW** desde el gestor de paquetes de tu sistema (`pacman`, `apt`, `dnf` o `brew`).
2. Coloca las fuentes de **Dear ImGui `v1.92.5`** en `third_party/imgui/` y (opcionalmente) **GoogleTest** en `third_party/googletest/`.
3. Configura CMake indicando modo offline:
   ```bash
   cmake -S . -B build -DARBORIS_OFFLINE=ON -DCMAKE_BUILD_TYPE=Release
   cmake --build build --parallel
   ```

</details>

---

## Compatibilidad con Code::Blocks e IDEs

| IDE | Archivo de apertura | Integración | Ejecución |
| :--- | :--- | :--- | :--- |
| **Code::Blocks** | `Arboris.cbp` | *Custom Makefile* con CMake o compilación nativa MSYS2 | `F9` |
| **Visual Studio Code** | Carpeta raíz (`.vscode/` + `CMakePresets.json`) | Extensión **C/C++** + **CMake Tools** listos para depurar | `F5` / `Ctrl+Shift+B` |
| **JetBrains CLion** | `CMakeLists.txt` | Soporte CMake nativo (`arboris` / `arboris_tests`) | `Shift+F10` |
| **Visual Studio 2022/2026** | Carpeta raíz | *Open a Local Folder* con caché CMake nativa | `F5` |
| **Qt Creator** | `CMakeLists.txt` | Proyecto CMake estándar (no requiere librerías Qt) | `Ctrl+R` |

> [!IMPORTANT]
> CMake `3.27+` declaró obsoleto el generador extra `CodeBlocks - MinGW Makefiles`. Para garantizar compatibilidad con versiones modernas de CMake y Code::Blocks, Arboris utiliza el flujo **Custom Makefile** (Método A) o compilación directa con MSYS2 (Método B), además de incluir configuración lista para usar en **Visual Studio Code** (`.vscode/` y `CMakePresets.json`).

<details open>
<summary><strong>Visual Studio Code — Compilación, ejecución y depuración lista para usar (Recomendado)</strong></summary>

1. Instala las extensiones recomendadas al abrir el proyecto (`.vscode/extensions.json`):
   - **C/C++** (`ms-vscode.cpptools`)
   - **CMake Tools** (`ms-vscode.cmake-tools`)
2. En Windows, asegúrate de tener **MSYS2 UCRT64** instalado en `C:\msys64\ucrt64\bin` (las tareas y depuración en `.vscode/` y `CMakePresets.json` ya inyectan esa ruta automáticamente).
3. Abre la carpeta raíz en VS Code:
   ```bash
   code .
   ```
4. Configura y compila desde terminal integrada o con **`Ctrl+Shift+B`** (`Arboris: Compilar`):
   ```powershell
   # Windows (MSYS2 UCRT64)
   cmake --preset msys2-ucrt64-release
   cmake --build build --parallel
   ```
   ```bash
   # Linux / macOS
   cmake --preset default-release
   cmake --build build --parallel
   ```
5. Pulsa **`F5`** para compilar y ejecutar **Arboris** con depuración GDB (`Ejecutar / Depurar Arboris`), o ejecuta las 47 pruebas unitarias con:
   ```bash
   ctest --test-dir build --output-on-failure
   ```

</details>

<details>
<summary><strong>Code::Blocks — Método A: CMake + Custom Makefile (Recomendado)</strong></summary>

1. Genera los Makefiles desde la raíz del proyecto (en Windows con `C:\msys64\ucrt64\bin` en el `PATH`):
   ```powershell
   cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=RelWithDebInfo
   ```
2. Abre `Arboris.cbp` en **Code::Blocks** (`File > Open...`). El proyecto ya está configurado como *Custom Makefile* con `cmake --build build --parallel` y targets `Debug`, `Release` y `Tests`.
3. Selecciona el target deseado (`Release` o `Debug` para la aplicación; `Tests` para compilar `arboris_tests`).
4. Pulsa **`F9`** (*Build and run*) para compilar y abrir **Arboris**.

</details>

<details>
<summary><strong>Code::Blocks — Método B: Compilación directa sin CMake</strong></summary>

Consulta la guía completa de rutas de inclusión (`third_party/imgui`, `third_party/imgui/backends`, `C:\msys64\ucrt64\include`) y librerías de enlazador (`glfw3`, `opengl32`, `gdi32`, `user32`, `shell32` en Windows; `glfw`, `GL`, `dl`, `pthread` en Linux) en [docs/IDE_SETUP_GUIDE.md](docs/IDE_SETUP_GUIDE.md).

</details>

---

## Complejidad algorítmica

Sea $n$ el número de nodos y $h$ la altura del árbol ($h = O(n)$ en el peor caso de ABB; $h = O(\log n)$ siempre en AVL):

| Operación | ABB (Promedio) | ABB (Peor caso) | AVL (Siempre) | Espacio auxiliar |
| :--- | :---: | :---: | :---: | :---: |
| **Inserción** | $O(\log n)$ | $O(n)$ | $O(\log n)$ | $O(h)$ |
| **Eliminación** | $O(\log n)$ | $O(n)$ | $O(\log n)$ | $O(h)$ |
| **Búsqueda Binaria (BST)** | $O(\log n)$ | $O(n)$ | $O(\log n)$ | $O(1)$ / $O(h)$ |
| **Balanceo manual (In-orden)** | $O(n)$ | $O(n)$ | N/A | $O(n)$ |
| **Recorridos (Pre / In / Post)** | $O(n)$ | $O(n)$ | $O(n)$ | $O(h)$ |
| **Búsqueda por Anchura (BFS)** | $O(n)$ | $O(n)$ | $O(n)$ | $O(n)$ |
| **Búsqueda por Profundidad (DFS)** | $O(n)$ | $O(n)$ | $O(n)$ | $O(h)$ |
| **Cálculo de Layout 2D** | $O(n)$ | $O(n)$ | $O(n)$ | $O(n)$ |

Para pseudocódigo detallado y diagramas de rotaciones `LL`, `RR`, `LR` y `RL`, consulta [docs/ALGORITHMS_AND_COMPLEXITY.md](docs/ALGORITHMS_AND_COMPLEXITY.md).

---

## Interfaz de línea de comandos (CLI)

```bash
./build/arboris --help
```

| Flag | Descripción |
| :--- | :--- |
| `-h`, `--help` | Muestra la ayuda de uso y las banderas disponibles. |
| `-v`, `--version` | Muestra la versión de Arboris y el estándar C++ compilado. |
| `--debug`, `--verbose` | Imprime en `stderr` trazas de rotaciones, eventos del algoritmo y diagnóstico OpenGL/GLFW. |
| `--theme <dark\|light>` | Inicia la interfaz gráfica en tema oscuro (predeterminado) o claro. |
| `--load <archivo>` | Carga un archivo `.arboris` al iniciar la aplicación. |

| Código de salida | Significado |
| :---: | :--- |
| `0` | Ejecución finalizada correctamente. |
| `1` | Error crítico en tiempo de ejecución (fallo de inicialización GLFW/OpenGL). |
| `2` | Argumentos de línea de comandos inválidos. |
| `3` | Error al cargar o leer el archivo de árbol solicitado. |

---

## Pruebas automatizadas

Las **47 pruebas unitarias** (`TC-01` a `TC-27` y extensiones v2.0) validan `arboris_core` (incluyendo `DynamicArray<T>`, `LinkedQueue<T>`, `LinkedStack<T>`, `TreeHistory`), `arboris_layout`, `arboris_persistence`, `InputValidation` y `App` sin abrir ventana gráfica:

```bash
cmake -S . -B build -DARBORIS_BUILD_TESTS=ON
cmake --build build --target arboris_tests --parallel
ctest --test-dir build --output-on-failure
```

Consulta el catálogo completo de casos de prueba y el protocolo manual de interfaz en [docs/TESTING_STRATEGY.md](docs/TESTING_STRATEGY.md).

---

## Estructura del proyecto

```text
Arboris/
├── CMakeLists.txt              # Targets CMake y configuración FetchContent / Offline
├── CMakePresets.json           # Presets listos para VS Code, terminal y MSYS2 UCRT64
├── Arboris.cbp                 # Proyecto configurado para Code::Blocks
├── .vscode/                    # Tareas, depuración (F5) y extensiones para VS Code
├── README.md                   # Guía principal del proyecto
├── ARCHITECTURE.md             # Capas, contratos C++17 y decisiones (ADRs)
├── CONTRIBUTING.md             # Flujo de ramas y Conventional Commits en español
├── CHANGELOG.md                # Historial de versiones
├── docs/                       # Especificación técnica, UI/UX, algoritmos e IDEs
│   └── assets/                 # Recursos gráficos vectoriales de documentación
├── src/                        # Código fuente organizado por dominio
├── tests/                      # Suite de pruebas unitarias (GoogleTest)
└── third_party/                # Respaldo opcional para compilación sin conexión
```

---

## Centro de documentación

| Documento | Contenido principal | Audiencia |
| :--- | :--- | :--- |
| [ARCHITECTURE.md](ARCHITECTURE.md) | *Screaming Architecture*, regla de dependencias, contratos C++17 y ADRs | Desarrolladores / Evaluadores |
| [docs/REQUIREMENTS.md](docs/REQUIREMENTS.md) | Requerimientos `RF-01`–`RF-12`, `RNF-01`–`RNF-06` y matriz de trazabilidad | Equipo / Docentes |
| [docs/ALGORITHMS_AND_COMPLEXITY.md](docs/ALGORITHMS_AND_COMPLEXITY.md) | Pseudocódigo, rotaciones `LL`/`RR`/`LR`/`RL`, BFS/DFS y complejidades | Estudiantes / Revisores |
| [docs/UI_UX_DESIGN.md](docs/UI_UX_DESIGN.md) | Layout, paletas Oscuro/Claro, estados de nodos, animaciones y errores | Diseño / Frontend GUI |
| [docs/IDE_SETUP_GUIDE.md](docs/IDE_SETUP_GUIDE.md) | Configuración en Code::Blocks, VS Code, CLion, Visual Studio y modo offline | Todos los usuarios |
| [docs/DEVELOPMENT_PLAN.md](docs/DEVELOPMENT_PLAN.md) | Planificación del sprint (Lunes 07/12 – Jueves 10/12), roles y gates diarios | Equipo / Docente |
| [docs/DEVELOPMENT_STANDARDS.md](docs/DEVELOPMENT_STANDARDS.md) | Estándares C++17, SOLID, RAII, sanitización y *Definition of Done* | Contribuidores |
| [docs/TESTING_STRATEGY.md](docs/TESTING_STRATEGY.md) | Catálogo de pruebas unitarias `TC-01`–`TC-24` y checklist manual | QA / Desarrolladores |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Flujo de ramas, *Conventional Commits* en español y checklist de PR | Contribuidores |
| [CHANGELOG.md](CHANGELOG.md) | Registro cronológico de cambios | Todos los usuarios |

---

## Hoja de ruta (Roadmap)

- [x] **Fase 1 — Especificación y arquitectura (Lunes 07/12)**: suite completa de documentación técnica, diseño UI/UX, guías multi-IDE y estrategia de pruebas.
- [x] **Fase 2 — Núcleo puro (`arboris_core` + `arboris_layout`) (Lunes 07/12 – Martes 08/12)**: implementación manual en C++17 de `DynamicArray<T>`, `LinkedQueue<T>`, `LinkedStack<T>`, ABB, AVL, recorridos, BFS/DFS, layout 2D y batería `TC-01`–`TC-27`.
- [x] **Fase 3 — Interfaz gráfica (`Visualization`) (Miércoles 09/12)**: paneles Dear ImGui, temas Oscuro/Claro, lienzo interactivo con interpolación y reproductor paso a paso.
- [x] **Fase 4 — Empaquetado y verificación multi-IDE (Jueves 10/12)**: `CMakeLists.txt`, `Arboris.cbp`, presets académicos y validación en Code::Blocks e IDEs modernos.
- [x] **Fase 5 — Arboris Estudio v2.0 y optimización (16/12)**: historial Deshacer/Rehacer con `LinkedStack`, comparador ABB vs AVL, ruta y LCA, exportación `.svg`, menú contextual, paleta `Ctrl+K`, pseudocódigo sincronizado, métricas en una pasada, bucle en reposo y entorno listo para VS Code.

Consulta el desglose diario y la asignación de módulos en [docs/DEVELOPMENT_PLAN.md](docs/DEVELOPMENT_PLAN.md).

---

## Ficha académica

| Campo | Detalle |
| :--- | :--- |
| **Proyecto** | Arboris — Visualizador Interactivo de Árboles Binarios (ABB / AVL) |
| **Asignatura** | Estructuras de Datos |
| **Universidad / Facultad** | Universidad de las Fuerzas Armadas ESPE |
| **Docente** | Ingeniera Mayra Alvarez |
| **Integrantes** | Anthony Aimacaña, Ronald Tipan y Lenin Tipantiza |
| **Periodo académico** | Diciembre 2026 |

---

## Contribución

Las contribuciones siguen flujo de ramas (`feature/...`, `bugfix/...`, `docs/...`) y **Conventional Commits** en español. Revisa [CONTRIBUTING.md](CONTRIBUTING.md) antes de abrir un Pull Request y consulta [CHANGELOG.md](CHANGELOG.md) para ver los cambios recientes.
