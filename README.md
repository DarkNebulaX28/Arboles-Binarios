# Arboris — Visualizador Interactivo de Árboles Binarios (ABB / AVL)

**Arboris** es una aplicación de escritorio escrita en **C++17** con interfaz gráfica moderna (**Dear ImGui + GLFW + OpenGL3**) para construir, explorar, balancear y animar árboles binarios de búsqueda (**ABB**) y árboles autobalanceados (**AVL**). Está diseñada para abrirse y compilarse tanto en **Code::Blocks** como en cualquier IDE moderno mediante **CMake**.

---

## Ficha académica

| Campo | Valor |
| :--- | :--- |
| **Proyecto** | Arboris — Visualizador Interactivo de Árboles Binarios |
| **Asignatura** | *Estructuras de Datos / Algoritmos (completar)* |
| **Universidad / Facultad** | *Completar según institución* |
| **Docente** | *Completar nombre del docente* |
| **Integrantes** | *Completar nombres y códigos* |
| **Periodo académico** | *Completar periodo* |

---

## Funcionalidades principales

- **Inserción interactiva y por lotes**: ingresa un entero individual o una secuencia separada por comas/espacios (por ejemplo `50, 25, 75, 10, 30`). No se permiten claves duplicadas; si el valor ya existe, la interfaz muestra un aviso en español y resalta el nodo existente.
- **Eliminación completa (3 casos clásicos)**: soporta borrado de nodos hoja, nodos con un hijo y nodos con dos hijos mediante reemplazo por el sucesor in-orden, animando cada paso.
- **Modo dual de balanceo (ABB / AVL)**:
  - **Modo ABB estándar**: inserta y elimina sin rotaciones automáticas, mostrando el Factor de Equilibrio (`FE`) de cada nodo y marcando los desequilibrios (`|FE| > 1`). Incluye el botón **Balancear árbol** para reconstruir el ABB en forma equilibrada en `O(n)`.
  - **Modo AVL automático**: detecta desequilibrios tras cada inserción o eliminación y ejecuta rotaciones simples (**LL**, **RR**) y dobles (**LR**, **RL**) con animación paso a paso.
- **Recorridos sistemáticos**: visualización animada de **Pre-orden** (`Raíz -> Izq -> Der`), **In-orden** (`Izq -> Raíz -> Der`) y **Post-orden** (`Izq -> Der -> Raíz`), mostrando la secuencia resultante en vivo.
- **Búsquedas graficadas**:
  - **Búsqueda por Anchura (BFS)**: recorrido por niveles mostrando el estado de la cola FIFO.
  - **Búsqueda por Profundidad (DFS)**: recorrido en profundidad mostrando el estado de la pila LIFO.
  - **Búsqueda Binaria (BST)**: descenso dirigido comparando contra cada clave hasta encontrar el valor o concluir que no existe.
- **Lienzo 2D interactivo**: paneo con arrastre, zoom centrado en el cursor, autoajuste al viewport, tema **Oscuro / Claro** e inspección de altura y `FE` por nodo.
- **Control de animación y utilidades**: reproducción continua, pausa, paso anterior/siguiente, control de velocidad (`0.25x` a `4.0x`), generador aleatorio sin duplicados y presets académicos listos para probar rotaciones.

---

## Stack tecnológico y librerías externas

| Componente | Versión | Rol en Arboris | Justificación de uso |
| :--- | :--- | :--- | :--- |
| **C++** | C++17 | Lenguaje principal | Estructuras de memoria seguras (`std::unique_ptr`), `std::optional`, `std::string_view` y compilación rápida. |
| **CMake** | `>= 3.20` | Sistema de construcción | Estándar multiplataforma compatible con Code::Blocks, VS Code, CLion, Visual Studio y Qt Creator. |
| **GLFW** | `3.4` | Ventana, contexto OpenGL e inputs | Librería C ligera y multiplataforma (Windows/Linux/macOS); evita acoplar la lógica a la API Win32 o X11. |
| **Dear ImGui** | `v1.92.5` | UI moderna y dibujo 2D (`ImDrawList`) | Renderizado inmediato de paneles, tema oscuro/claro y primitivas vectoriales 2D sin requerir frameworks pesados ni cargadores externos como GLAD/GLEW (usa `imgui_impl_opengl3_loader.h`). |
| **GoogleTest** | `v1.18.0` | Pruebas unitarias (opcional) | Solo se compila en el target `arboris_tests` cuando `-DARBORIS_BUILD_TESTS=ON`; no añade peso al binario final. |

> **Modo automático vs. modo manual**: Por defecto, `CMakeLists.txt` descarga **GLFW**, **Dear ImGui** y **GoogleTest** automáticamente con `FetchContent` la primera vez que configuras el proyecto. Si trabajarás sin conexión a internet o prefieres usar librerías del sistema, consulta la sección de instalación offline en [docs/IDE_SETUP_GUIDE.md](docs/IDE_SETUP_GUIDE.md).

---

## Instalación de requisitos y compilación paso a paso

### 1. Requisitos previos por sistema operativo

#### Windows (MSYS2 UCRT64 — Recomendado para Code::Blocks y terminal)

1. Descarga e instala **MSYS2** desde su sitio oficial (`msys2.org`) en la ruta por defecto (`C:\msys64`).
2. Abre la terminal **MSYS2 UCRT64** desde el menú Inicio y actualiza la base de paquetes:
   ```bash
   pacman -Syu
   ```
3. Instala el compilador GCC, CMake, Ninja/Make, Git y (opcionalmente) GLFW para compilación offline:
   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-make mingw-w64-ucrt-x86_64-glfw git
   ```
4. Agrega `C:\msys64\ucrt64\bin` a la variable de entorno `PATH` de Windows para que `g++`, `cmake` y `mingw32-make` estén disponibles desde PowerShell, CMD y Code::Blocks.
5. Verifica la instalación en una nueva terminal PowerShell:
   ```powershell
   g++ --version
   cmake --version
   mingw32-make --version
   ```

#### Linux (Ubuntu / Debian, Fedora, Arch)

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

#### macOS

1. Instala las herramientas de línea de comandos de Xcode:
   ```bash
   xcode-select --install
   ```
2. Instala CMake y GLFW con Homebrew:
   ```bash
   brew install cmake ninja glfw
   ```

---

### 2. Clonar, compilar y ejecutar desde terminal

1. Clona el repositorio y entra en la carpeta raíz:
   ```bash
   git clone https://github.com/DarkNebulaX28/Arboles-Binarios.git
   cd Arboles-Binarios
   ```
2. Configura el proyecto con CMake (descargará Dear ImGui y GLFW si no están instalados localmente):
   ```bash
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
   ```
   > En Windows con MinGW fuera de MSYS2 Bash, especifica el generador si es necesario:
   > `cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release`
3. Compila el ejecutable:
   ```bash
   cmake --build build --parallel
   ```
4. Ejecuta la aplicación:
   - **Windows**: `.\build\arboris.exe`
   - **Linux / macOS**: `./build/arboris`

---

## Cómo abrir y ejecutar en Code::Blocks

CMake 3.27+ marcó como obsoleto el generador extra `CodeBlocks - MinGW Makefiles`, por lo que **Arboris** soporta dos formas limpias de trabajar en Code::Blocks:

### Método A: Proyecto `Custom Makefile` respaldado por CMake (Recomendado)

1. Genera los Makefiles desde la raíz del repositorio:
   ```powershell
   cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug
   ```
2. Abre **Code::Blocks** y abre el archivo `Arboris.cbp` (o crea uno nuevo con **File > New > Project > Custom Makefile** apuntando a la raíz del proyecto).
3. En **Project > Properties**:
   - Marca la casilla **This is a custom Makefile**.
   - En **Project > Build options > Make commands**, configura:
     - **Build project/target**: `cmake --build build`
     - **Clean project/target**: `cmake --build build --target clean`
4. En **Project > Properties > Build targets**, verifica que **Output filename** apunte a `build\arboris.exe` (Windows) o `build/arboris` (Linux).
5. Presiona **`F9`** (*Build and run*) para compilar y abrir la ventana gráfica.

### Método B: Compilación nativa en Code::Blocks sin CMake

Si prefieres compilar directamente con el sistema interno de Code::Blocks usando los paquetes instalados en MSYS2 (`mingw-w64-ucrt-x86_64-glfw`) y las fuentes de Dear ImGui en `third_party/imgui`, sigue los pasos detallados en [docs/IDE_SETUP_GUIDE.md](docs/IDE_SETUP_GUIDE.md).

---

## Apertura en otros IDEs modernos

- **Visual Studio Code**: abre la carpeta raíz con la extensión oficial **CMake Tools** instalada; selecciona el kit GCC/Clang/MSVC y pulsa `F5`.
- **CLion**: usa **File > Open** sobre el archivo `CMakeLists.txt` raíz; CLion detectará automáticamente los targets `arboris` y `arboris_tests`.
- **Visual Studio (2022 / 2026)**: selecciona **Abrir una carpeta local** sobre la raíz; Visual Studio configurará CMake de forma nativa.
- **Qt Creator**: abre `CMakeLists.txt` mediante **File > Open File or Project** (no requiere tener Qt instalado).

---

## Opciones de línea de comandos y códigos de salida

Puedes iniciar el binario con banderas de diagnóstico o configuración inicial:

```bash
./build/arboris --help
```

| Flag | Descripción |
| :--- | :--- |
| `-h`, `--help` | Muestra la ayuda de uso y todas las opciones disponibles. |
| `-v`, `--version` | Muestra la versión de Arboris y el estándar C++ compilado. |
| `--debug`, `--verbose` | Activa trazas detalladas en consola (rotaciones, pasos de algoritmo y eventos de ventana). |
| `--theme <dark\|light>` | Inicia la interfaz en tema oscuro (predeterminado) o claro. |

| Código de salida | Significado |
| :---: | :--- |
| `0` | Ejecución finalizada correctamente. |
| `1` | Error general en tiempo de ejecución (por ejemplo, fallo al inicializar GLFW u OpenGL). |
| `2` | Argumentos de línea de comandos inválidos. |
| `3` | Error al cargar un archivo de árbol o preset solicitado. |

---

## Ejecución de pruebas unitarias

La lógica de dominio (`arboris_core`), el cálculo de coordenadas (`arboris_layout`) y la validación de entradas (`InputValidation`) se prueban sin abrir ventana gráfica:

```bash
cmake -S . -B build -DARBORIS_BUILD_TESTS=ON
cmake --build build --target arboris_tests --parallel
ctest --test-dir build --output-on-failure
```

---

## Estructura del repositorio

```text
Arboris/
├── CMakeLists.txt              # Orquestación de targets y FetchContent
├── Arboris.cbp                 # Proyecto configurado para Code::Blocks
├── README.md                   # Guía principal y puesta en marcha
├── ARCHITECTURE.md             # Diseño de arquitectura, módulos y ADRs
├── CONTRIBUTING.md             # Flujo Git y Conventional Commits en español
├── CHANGELOG.md                # Historial de cambios del proyecto
├── docs/                       # Suite completa de documentación técnica
├── src/                        # Código fuente agrupado por dominio
├── tests/                      # Pruebas unitarias automatizadas (GoogleTest)
└── third_party/                # Respaldo opcional para compilación offline
```

---

## Índice de documentación

- [ARCHITECTURE.md](ARCHITECTURE.md) — Arquitectura Screaming + Hexagonal + Vertical Slice, diagrama de capas, contratos y ADRs.
- [docs/REQUIREMENTS.md](docs/REQUIREMENTS.md) — Requerimientos funcionales (`RF-01` a `RF-12`), no funcionales (`RNF-01` a `RNF-06`) y matriz de trazabilidad.
- [docs/ALGORITHMS_AND_COMPLEXITY.md](docs/ALGORITHMS_AND_COMPLEXITY.md) — Especificación formal de ABB, AVL, rotaciones (`LL`, `RR`, `LR`, `RL`), balanceo manual, recorridos, BFS, DFS, layout 2D y complejidades.
- [docs/UI_UX_DESIGN.md](docs/UI_UX_DESIGN.md) — Diseño de interfaz moderna, paletas oscura y clara, estados visuales de nodos, animaciones y mensajes de error.
- [docs/IDE_SETUP_GUIDE.md](docs/IDE_SETUP_GUIDE.md) — Configuración detallada para Code::Blocks, VS Code, CLion, Visual Studio, Qt Creator y modo offline.
- [docs/DEVELOPMENT_STANDARDS.md](docs/DEVELOPMENT_STANDARDS.md) — Estándares C++17, SOLID, RAII, manejo de errores, seguridad de entradas y Definition of Done.
- [docs/TESTING_STRATEGY.md](docs/TESTING_STRATEGY.md) — Estrategia de pruebas unitarias, catálogo `TC-01` a `TC-24` y pruebas manuales de UI.
- [CONTRIBUTING.md](CONTRIBUTING.md) — Guía de ramas, Conventional Commits en español y checklist de Pull Request.
- [CHANGELOG.md](CHANGELOG.md) — Registro cronológico de versiones.
