# Guía de Configuración en IDEs y Compilación — Arboris

Esta guía explica paso a paso cómo preparar el entorno, instalar dependencias (de forma automática o manual/offline) y abrir **Arboris** en **Code::Blocks** y en otros IDEs modernos de C++.

---

## 1. Estrategia de dependencias (Automática vs. Manual)

**Arboris** usa **Dear ImGui `v1.92.5`**, **GLFW `3.4`** y **GoogleTest `v1.18.0`** (solo para pruebas):

- **Modo automático (recomendado con internet)**: `CMakeLists.txt` descarga e integra estas librerías automáticamente mediante `FetchContent` dentro de `build/_deps/`. No necesitas copiar archivos a mano.
- **Modo manual / offline (sin internet durante la compilación)**:
  1. Instala **GLFW** mediante el gestor de tu sistema (`pacman` en MSYS2, `apt`/`dnf` en Linux, `brew` en macOS).
  2. Coloca las fuentes de Dear ImGui en `third_party/imgui/` y las de GoogleTest (opcional) en `third_party/googletest/`.
  3. Configura CMake con `-DARBORIS_OFFLINE=ON` para que use las copias locales en lugar de descargar.

---

## 2. Configuración paso a paso en Code::Blocks

> **Nota importante sobre el compilador en Windows**: Code::Blocks `20.03` incluía por defecto una versión antigua de MinGW (GCC 8.1) con soporte incompleto para herramientas modernas. Usa **Code::Blocks `25.03`** o instala **MSYS2 UCRT64** (GCC 13/14+) siguiendo [README.md](../README.md) y enlaza ese compilador en Code::Blocks.

### Paso previo: verificar el compilador en Code::Blocks
1. Abre **Code::Blocks**.
2. Ve a **Settings > Compiler...**.
3. Selecciona **GNU GCC Compiler** y abre la pestaña **Toolchain executables**.
4. Verifica que **Compiler's installation directory** apunte a `C:\msys64\ucrt64` (si usas MSYS2 UCRT64) y que en **Program Files** estén:
   - C compiler: `gcc.exe`
   - C++ compiler: `g++.exe`
   - Linker for dynamic libs: `g++.exe`
   - Make program: `mingw32-make.exe`
5. En **Compiler Flags**, asegúrate de tener habilitado C++17 (`-std=c++17`) si usas compilación directa.

---

### Método A: CMake + Custom Makefile en Code::Blocks (Recomendado)

CMake `3.27+` declaró obsoleto el generador `CodeBlocks - MinGW Makefiles`. La forma estable y oficial de usar CMake dentro de Code::Blocks es generar Makefiles estándar de MinGW y vincularlos mediante **Custom Makefile**:

1. Abre una terminal en la carpeta raíz `Arboris/` y genera la carpeta `build/`:
   ```bash
   cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug
   ```
   *(En Linux/macOS omite `-G "MinGW Makefiles"`).*
2. En **Code::Blocks**, abre `Arboris.cbp` con **File > Open...** (si creas el proyecto desde cero: **File > New > Project > Custom Makefile**, selecciona la carpeta raíz de `Arboris`).
3. Haz clic derecho sobre el proyecto en el panel izquierdo y abre **Properties...**:
   - En la pestaña **Project settings**, marca **This is a custom Makefile** y escribe `Makefile` (o deja el flujo delegado a CMake abajo).
4. Ve a **Project > Build options...** y abre la pestaña **Make commands**:
   - **Build project/target**: `cmake --build build`
   - **Compile single file**: `cmake --build build`
   - **Clean project/target**: `cmake --build build --target clean`
   - **Dist-clean project/target**: `cmake --build build --target clean`
5. Vuelve a **Project > Properties... > Build targets**:
   - Selecciona el target `Debug` (o `Release`).
   - En **Output filename**, coloca `build\arboris.exe` (Windows) o `build/arboris` (Linux).
   - Marca **Pause when execution ends** si deseas ver la salida de consola al cerrar.
6. Pulsa **`F9`** (*Build and run*). Code::Blocks compilará con CMake/MinGW y abrirá la ventana gráfica de Arboris.

---

### Método B: Compilación directa en Code::Blocks sin CMake

Útil si un laboratorio o máquina exige compilar solo con `.cbp` sin ejecutar `cmake`:

1. Instala GLFW en MSYS2 UCRT64:
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-glfw
   ```
2. Descarga Dear ImGui (`v1.92.5`) y copia en `third_party/imgui/` los archivos `.h` y `.cpp` raíz (`imgui.cpp`, `imgui_draw.cpp`, `imgui_tables.cpp`, `imgui_widgets.cpp`, `imgui.h`, `imconfig.h`, `imgui_internal.h`, `imstb_*.h`) más `backends/imgui_impl_glfw.cpp/.h` y `backends/imgui_impl_opengl3.cpp/.h` y `backends/imgui_impl_opengl3_loader.h`.
3. En Code::Blocks (**Project > Add files recursively...**), añade `src/` y los archivos listados de `third_party/imgui/`.
4. En **Project > Build options...**:
   - **Compiler settings > Other compiler options**: agrega `-std=c++17 -Wall -Wextra`.
   - **Search directories > Compiler**: agrega `src`, `third_party/imgui`, `third_party/imgui/backends` y `C:\msys64\ucrt64\include` (Windows).
   - **Search directories > Linker**: agrega `C:\msys64\ucrt64\lib` (Windows).
   - **Linker settings > Link libraries**:
     - **Windows**: `glfw3`, `opengl32`, `gdi32`, `user32`, `shell32`
     - **Linux**: `glfw`, `GL`, `dl`, `pthread`
5. Pulsa **`F9`** para compilar y ejecutar.

---

## 3. Otros IDEs modernos

### Visual Studio Code
1. Instala las extensiones **C/C++** (`ms-vscode.cpptools`) y **CMake Tools** (`ms-vscode.cmake-tools`).
2. Abre la carpeta `Arboris/` con **File > Open Folder...**.
3. En la barra inferior (o paleta `Ctrl+Shift+P` -> `CMake: Select a Kit`), elige tu compilador (`GCC ... ucrt64`, `Clang` o `Visual Studio`).
4. Selecciona el target `arboris` y pulsa **`F5`** o el botón **Run** en la barra inferior.

### JetBrains CLion
1. Selecciona **File > Open...** y elige la carpeta raíz `Arboris/` (o `CMakeLists.txt`).
2. CLion detectará automáticamente los perfiles `Debug`/`Release` y los targets `arboris` y `arboris_tests`.
3. Elige `arboris` en el selector superior derecho y pulsa **Run** (`Shift+F10`).

### Visual Studio (2022 / 2026 en Windows)
1. Abre Visual Studio y selecciona **Abrir una carpeta local** sobre `Arboris/`.
2. Asegúrate de tener instalada la carga de trabajo **Desarrollo para el escritorio con C++** (incluye soporte nativo de CMake).
3. Espera a que termine la generación de caché CMake, selecciona `arboris.exe` en el menú de inicio superior y pulsa **`F5`**.

### Qt Creator
1. Abre **File > Open File or Project...** y selecciona `CMakeLists.txt`.
2. Selecciona un Kit de compilador Desktop (GCC/Clang/MSVC) — **no necesitas librerías de Qt instaladas**.
3. Compila y ejecuta con **`Ctrl+R`**.

---

## 4. Solución de problemas frecuentes (Troubleshooting)

| Error o síntoma | Causa probable | Solución |
| :--- | :--- | :--- |
| `mingw32-make` o `g++` no se reconoce en Windows | Falta `C:\msys64\ucrt64\bin` en el `PATH` | Agrega la ruta a las variables de entorno del sistema y reinicia Code::Blocks/terminal. |
| Error de compilación con `std::optional` o `structured bindings` | Compilador en modo C++11/C++14 por defecto | Verifica `-std=c++17` en `CMakeLists.txt` o en **Build options** de Code::Blocks. |
| `undefined reference to glfwInit` / `glClear` | Faltan librerías en el enlazador | En Windows enlaza `glfw3`, `opengl32`, `gdi32`, `user32`, `shell32` en ese orden. |
| La ventana gráfica abre y se cierra al instante o falla OpenGL | Driver gráfico sin soporte OpenGL 3.2+ | Actualiza el driver de GPU; ejecuta `./build/arboris --debug` desde terminal para ver el mensaje exacto. |
| `FetchContent` falla al descargar Dear ImGui o GLFW | Sin acceso a internet o proxy corporativo | Usa `-DARBORIS_OFFLINE=ON` con las librerías locales o `pacman`/`apt` según la Sección 1. |
| Code::Blocks dice *"Nothing to be done"* o no encuentra el binario | **Output filename** no coincide con `build/arboris.exe` | Ajusta la ruta exacta del ejecutable en **Project > Properties > Build targets**. |
