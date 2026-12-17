# Especificación de Requerimientos — Arboris

Este documento define los requerimientos funcionales, no funcionales y criterios de aceptación de **Arboris** (*Visualizador Interactivo de Árboles Binarios — ABB / AVL*).

---

## 1. Propósito, alcance y actores

- **Propósito**: Proveer una herramienta interactiva en C++17 con interfaz gráfica moderna para construir árboles binarios de búsqueda, observar su comportamiento estructural y estudiar algoritmos de balanceo, recorridos sistemáticos y búsquedas en grafo.
- **Actores**:
  - **Estudiante**: ingresa valores, ejecuta operaciones, controla la velocidad de las animaciones y compara el modo ABB frente al modo AVL.
  - **Docente / Evaluador**: valida casos clásicos (rotaciones simples/dobles, eliminación de raíz con dos hijos, recorridos y búsquedas) mediante presets o entradas manuales.

### Glosario clave

- **ABB (BST)**: Árbol Binario de Búsqueda donde para todo nodo, las claves del subárbol izquierdo son estrictamente menores y las del derecho estrictamente mayores.
- **AVL**: Árbol binario de búsqueda autobalanceado donde todo nodo cumple `|FE(n)| <= 1`.
- **Factor de Equilibrio (`FE`)**: `FE(n) = altura(subárbol_izquierdo) - altura(subárbol_derecho)`, con `altura(nullptr) = 0` y `altura(hoja) = 1`.

---

## 2. Requerimientos Funcionales (RF)

### RF-01: Inserción individual y por lotes
- **Descripción**: El usuario debe poder ingresar un número entero individual o una lista separada por comas o espacios (ejemplo: `50, 20, 70, 10`) e insertarlos en el árbol.
- **Reglas de negocio**:
  - Rango permitido por clave: `-999999` a `999999`.
  - Límite recomendado en UI: hasta `250` nodos para mantener legibilidad visual.
  - No se permiten duplicados; si la clave ya existe, se informa al usuario en español y se resalta el nodo existente.
- **Criterios de aceptación**:
  - Al insertar `50`, se crea la raíz si el árbol estaba vacío.
  - Al insertar `50, 30, 70`, el árbol ubica `30` a la izquierda y `70` a la derecha, actualizando las coordenadas 2D de forma animada.

### RF-02: Eliminación de nodos (3 casos)
- **Descripción**: El usuario puede eliminar cualquier clave existente escribiéndola en el campo de eliminación o seleccionando el nodo directamente en el lienzo.
- **Reglas de negocio**:
  - **Caso 1 (Hoja)**: se desvincula y libera el nodo.
  - **Caso 2 (Un hijo)**: el padre adopta al único hijo del nodo eliminado.
  - **Caso 3 (Dos hijos)**: permite al usuario escoger entre reemplazar por el **menor de los mayores** (sucesor in-orden: mínimo del subárbol derecho) o por el **mayor de los menores** (predecesor in-orden: máximo del subárbol izquierdo), manteniendo intacta la propiedad de orden del ABB.
- **Criterios de aceptación**:
  - Eliminar la raíz cuando tiene dos hijos mantiene intacta la propiedad de orden del ABB.
  - Intentar eliminar una clave inexistente muestra un aviso claro sin alterar el árbol.

### RF-03: Modo dual ABB estándar y AVL automático
- **Descripción**: La interfaz debe permitir alternar entre **Modo ABB** y **Modo AVL**.
- **Reglas de negocio**:
  - En **Modo ABB**, las inserciones y eliminaciones no ejecutan rotaciones automáticas; los nodos con `|FE| > 1` se marcan visualmente como desequilibrados.
  - En **Modo AVL**, tras cada inserción o eliminación se evalúa `FE` hacia la raíz y se ejecutan automáticamente las rotaciones `LL`, `RR`, `LR` o `RL` necesarias.
  - Al cambiar de ABB a AVL con un árbol ya existente y desequilibrado, el sistema ofrece balancearlo automáticamente para cumplir el invariante AVL.
- **Criterios de aceptación**:
  - Insertar `30, 20, 10` en modo AVL ejecuta una rotación `LL` dejando `20` como raíz.
  - Insertar `10, 30, 20` en modo AVL ejecuta una rotación doble `RL` dejando `20` como raíz.

### RF-04: Balanceo manual bajo demanda en modo ABB
- **Descripción**: En modo ABB, el usuario dispone de un botón **Balancear árbol** para equilibrar un árbol degenerado o desbalanceado.
- **Reglas de negocio**: Se reconstruye el árbol en `O(n)` a partir de su recorrido In-orden eligiendo recursivamente el punto medio como raíz.
- **Criterios de aceptación**: Un árbol degenerado de `15` nodos en línea (`altura = 15`) pasa a `altura = 4` y `|FE| <= 1` en todos sus nodos tras pulsar **Balancear árbol**.

### RF-05: Recorridos sistemáticos (Pre-orden, In-orden, Post-orden)
- **Descripción**: El usuario puede ejecutar y animar los tres recorridos en profundidad clásicos.
- **Criterios de aceptación**:
  - **Pre-orden** visita `Raíz -> Izq -> Der`.
  - **In-orden** visita `Izq -> Raíz -> Der` (siempre produce una secuencia ascendente en un ABB válido).
  - **Post-orden** visita `Izq -> Der -> Raíz`.
  - La barra inferior muestra la secuencia acumulada en tiempo real mientras cada nodo se ilumina en el lienzo.

### RF-06: Búsqueda por Anchura (BFS)
- **Descripción**: Recorre el árbol nivel por nivel desde la raíz utilizando la cola FIFO propia (`LinkedQueue`), permitiendo opcionalmente detenerse al encontrar un valor objetivo.
- **Criterios de aceptación**:
  - Los nodos se visitan en orden estricto de nivel (`profundidad 0, 1, 2...` de izquierda a derecha).
  - El panel de reproducción muestra el contenido actual de la cola FIFO en cada paso.

### RF-07: Búsqueda por Profundidad (DFS) y Búsqueda Binaria (BST)
- **Descripción**: El usuario puede ejecutar una búsqueda en profundidad general (DFS con la pila LIFO propia `LinkedStack`) o una búsqueda binaria dirigida (comparando `clave < actual` / `clave > actual`).
- **Criterios de aceptación**:
  - Si el valor existe, el nodo objetivo queda resaltado en estado *Encontrado* y se reporta el número de comparaciones/pasos.
  - Si no existe, se muestra el mensaje `"El valor X no se encuentra en el árbol"` al finalizar la traza.

### RF-08: Lienzo 2D interactivo e inspección de nodos
- **Descripción**: Área central gráfica que muestra nodos, aristas, claves, altura y `FE` de cada nodo.
- **Criterios de aceptación**:
  - Soporta arrastre con el ratón para mover el lienzo (*pan*), rueda del ratón para *zoom* y botón **Centrar vista**.
  - Al pasar el cursor o hacer clic sobre un nodo se resalta y se muestran sus propiedades (`clave`, `altura`, `FE`, `padre`, `hijo izq`, `hijo der`).

### RF-09: Reproductor de animaciones paso a paso
- **Descripción**: Control temporal de cualquier algoritmo ejecutado.
- **Criterios de aceptación**: Incluye botones **Reproducir / Pausar**, **Paso anterior**, **Paso siguiente**, **Ir al final** y deslizador de velocidad (`0.25x` a `4.0x`).

### RF-10: Panel de métricas y generador aleatorio
- **Descripción**: Muestra en tiempo real cantidad de nodos, altura total, estado de equilibrio (`Balanceado` / `Desequilibrado`), valor mínimo y máximo. Incluye botón **Generar aleatorio** (`N` nodos sin duplicados) y botón **Limpiar árbol**.
- **Criterios de aceptación**: Las métricas se recalculan inmediatamente tras cada inserción, eliminación o balanceo.

### RF-11: Presets académicos y persistencia local
- **Descripción**: Incluye árboles predefinidos para demostrar casos de estudio (ej. *Degenerado derecho*, *Caso rotación LR*, *Árbol completo de 7 nodos*) y opción para guardar/cargar el árbol actual en archivo local.
- **Criterios de aceptación**: Cargar un preset reemplaza el estado actual tras confirmación y ajusta la cámara automáticamente al centro del nuevo árbol.

### RF-12: Validación de entradas y modo diagnóstico CLI
- **Descripción**: Toda entrada textual se valida antes de llegar al núcleo y la aplicación soporta banderas `--help`, `--version`, `--debug`, `--verbose` y `--theme`.
- **Criterios de aceptación**: Entradas como `"abc"`, `""` o `"99999999"` muestran un error descriptivo en español sin cerrar la aplicación ni mostrar trazas de pila al usuario final.

---

## 3. Requerimientos No Funcionales (RNF)

| ID | Categoría | Requerimiento | Métrica / Verificación |
| :--- | :--- | :--- | :--- |
| **RNF-01** | Rendimiento | Fluidez visual en el lienzo | Mantener `>= 60 FPS` con hasta `250` nodos en pantalla y animaciones activas. |
| **RNF-02** | Portabilidad | Ejecución multiplataforma | Compilar y ejecutar sin cambios de código en Windows (MinGW-w64), Linux (GCC/Clang) y macOS. |
| **RNF-03** | Compatibilidad IDE | Apertura directa en IDEs | Abrir, compilar y ejecutar desde **Code::Blocks** (`Arboris.cbp`) y cualquier IDE con soporte CMake (VS Code, CLion, Visual Studio, Qt Creator). |
| **RNF-04** | Usabilidad | Interfaz moderna y legible | Tema oscuro y tema claro con contraste legible; estados de nodo diferenciados por color y forma/borde. |
| **RNF-05** | Mantenibilidad | Separación dominio / UI | `TreeCore` y `TreeLayout` deben compilar sin enlazar GLFW, OpenGL ni Dear ImGui. |
| **RNF-06** | Confiabilidad | Cobertura de pruebas | El 100% de las operaciones de `TreeCore`, `TreeLayout` e `InputValidation` cubiertas por pruebas unitarias en `arboris_tests`. |
| **RNF-07** | Implementación manual | Cero contenedores STL ni librerías de grafos | Prohibido usar `<vector>`, `<queue>`, `<stack>`, `<list>`, `<set>`, `<map>`, `<algorithm>` o librerías especializadas de árboles/grafos en `TreeCore`, `TreeLayout` e `InputValidation`; toda estructura auxiliar debe ser propia y libre de fugas de memoria (`TC-25` a `TC-27`). |

---

## 4. Matriz de trazabilidad

| Requerimiento | Módulo principal (`src/`) | Casos de prueba (`docs/TESTING_STRATEGY.md`) |
| :--- | :--- | :--- |
| `RF-01` Inserción y duplicados | `TreeCore/BinarySearchTree`, `InputValidation` | `TC-01`, `TC-02`, `TC-21`, `TC-22` |
| `RF-02` Eliminación (3 casos) | `TreeCore/BinarySearchTree` | `TC-03`, `TC-04`, `TC-05`, `TC-06` |
| `RF-03` Modo dual y rotaciones AVL | `TreeCore/Balancing` | `TC-07`, `TC-08`, `TC-09`, `TC-10`, `TC-11`, `TC-12` |
| `RF-04` Balanceo manual ABB | `TreeCore/Balancing` | `TC-13`, `TC-14` |
| `RF-05` Recorridos Pre/In/Post | `TreeCore/Traversals` | `TC-15`, `TC-16`, `TC-17` |
| `RF-06` Búsqueda por Anchura (BFS) | `TreeCore/GraphSearch` | `TC-18` |
| `RF-07` Búsqueda DFS y Binaria | `TreeCore/GraphSearch`, `TreeCore/BinarySearchTree` | `TC-19`, `TC-20` |
| `RF-08` Lienzo 2D y no superposición | `TreeLayout`, `Visualization` | `TC-23`, `TC-24`, Prueba manual `UI-01` |
| `RF-09` Reproductor de animaciones | `TreeCore/Events`, `Visualization` | Prueba manual `UI-02` |
| `RF-10` Métricas y generador aleatorio | `TreeCore/Nodes`, `Visualization` | `TC-12`, Prueba manual `UI-03` |
| `RF-11` Presets y persistencia | `Persistence`, `Visualization` | Prueba manual `UI-04` |
| `RF-12` Validación y CLI | `InputValidation`, `App` | `TC-21`, `TC-22`, Prueba manual `CLI-01` |
| `RNF-07` Estructuras 100% a mano | `TreeCore/Structures` | `TC-25`, `TC-26`, `TC-27` |
