# Estándares de Desarrollo — Arboris

Este documento establece las reglas de calidad de código, arquitectura, manejo de errores, seguridad de entradas y criterios de entrega para todo el código fuente de **Arboris**.

---

## 1. Principios de diseño e ingeniería

- **Screaming Architecture**: la estructura de `src/` expresa los dominios del sistema (`TreeCore`, `TreeLayout`, `InputValidation`, `Persistence`, `Visualization`, `App`), nunca el nombre de los frameworks.
- **Independencia del núcleo**: `TreeCore` y `TreeLayout` son bibliotecas puras en C++17; tienen prohibido incluir `imgui.h`, `GLFW/glfw3.h` o encabezados de OpenGL.
- **Principios SOLID**:
  - *Single Responsibility*: cada clase o función resuelve un único problema (por ejemplo, `AvlBalancer` no formatea texto de UI).
  - *Open/Closed*: nuevos recorridos o formatos de persistencia se añaden sin modificar los algoritmos base de inserción/eliminación.
  - *Dependency Inversion*: `Persistence` define interfaces puras (`ITreeRepository`) implementadas en la capa de adaptadores.
- **Prohibición de contenedores STL y librerías especializadas + RAII propio (Regla de los 5)**:
  - Queda estrictamente prohibido incluir `<vector>`, `<queue>`, `<stack>`, `<list>`, `<deque>`, `<set>`, `<map>`, `<unordered_map>`, `<algorithm>` o librerías externas de árboles/grafos en `src/TreeCore/`, `src/TreeLayout/` y `src/InputValidation/`.
  - Toda asignación dinámica (`new`/`delete`, `new[]`/`delete[]`) queda encapsulada exclusivamente dentro de las clases propietarias (`BinaryTree`, `DynamicArray<T>`, `LinkedQueue<T>`, `LinkedStack<T>`), las cuales implementan destructor, constructor/asignación por copia profunda y movimiento (Regla de los 5) para evitar fugas y dobles liberaciones.

---

## 2. Convenciones de código y nombrado

- **Idioma técnico**:
  - Clases, métodos, variables, namespaces y archivos de código fuente en **inglés descriptivo** (ejemplo: `validateIntegerInput`, `balanceFactor`, `rotateLeft`). Evitar abreviaturas opacas (`valInt`, `bf`, `rotL`).
  - Comentarios de diseño ("por qué"), mensajes al usuario, documentación y commits en **español**.
- **Formato y estilo**:
  - Estándar **C++17** estricto (`CMAKE_CXX_EXTENSIONS OFF`).
  - Advertencias habilitadas: `-Wall -Wextra -Wpedantic` (en MSVC `/W4`). Ningún warning sin justificar en código nuevo.
  - Formateo automático con `.clang-format` (indentación 4 espacios, llaves estilo Allman o K&R consistente en todo el repo, límite de 100 columnas).
  - Análisis estático opcional con `clang-tidy`.

---

## 3. Manejo de errores, logging y códigos de salida

- **Errores orientados al usuario**: los fallos de entrada o de archivo se devuelven mediante `OperationResult<T>` con un mensaje claro en español que indica qué pasó y cómo corregirlo. Nunca se muestran *stack traces* ni punteros internos en la interfaz.
- **Modo diagnóstico (`--debug` / `--verbose`)**: cuando se inicia Arboris con `--debug` o `--verbose`, el logger imprime en `stderr` la traza de eventos, rotaciones ejecutadas y detalles de inicialización OpenGL/GLFW.
- **Códigos de salida del proceso**:
  - `0`: salida normal.
  - `1`: error crítico de entorno gráfico (fallo de GLFW/OpenGL).
  - `2`: argumentos de línea de comandos inválidos.
  - `3`: error de lectura/escritura en archivo solicitado por CLI.

---

## 4. Seguridad, sanitización y dependencias

- **Sanitización de entradas**: `InputValidation` rechaza cadenas vacías, caracteres no numéricos, desbordamientos de `int32_t`, valores fuera del rango visual (`-999999` a `999999`) y lotes que excedan el límite de `250` nodos.
- **Cero rutas o secretos hardcodeados**: no incluir rutas absolutas de desarrollador (`C:\Users\...`) ni credenciales en el código fuente. Usar rutas relativas al ejecutable o diálogos de archivo.
- **Minimalismo de dependencias**: antes de añadir una librería externa, verificar si la biblioteca estándar de C++17 lo resuelve. Cualquier librería nueva requiere justificación escrita en `README.md` y soporte en `CMakeLists.txt`.

---

## 5. Definition of Done (DoD)

Ninguna funcionalidad o corrección se considera terminada hasta cumplir todos los puntos:

- [ ] Compila sin errores ni warnings nuevos con `-Wall -Wextra -Wpedantic` en C++17.
- [ ] Pasa el formateo con `clang-format`.
- [ ] `TreeCore`, `TreeLayout` e `InputValidation` no incluyen contenedores STL (`<vector>`, `<queue>`, `<stack>`, `<list>`, `<set>`, `<map>`, `<algorithm>`) ni librerías de UI o ventana.
- [ ] Todas las pruebas unitarias en `ctest` pasan al 100% sin fugas de memoria y el cambio incluye casos de prueba nuevos si aplica.
- [ ] La nueva funcionalidad o flag CLI está documentada en `README.md` (`--help`) y en la carpeta `docs/`.
- [ ] Probado manualmente en **Code::Blocks** o compilación MinGW/GCC equivalente.
