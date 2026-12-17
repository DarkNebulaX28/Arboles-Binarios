# Estrategia de Pruebas — Arboris

Este documento define el plan de pruebas unitarias automatizadas (sin entorno gráfico) y pruebas manuales de interfaz e integración multi-IDE para **Arboris**.

---

## 1. Enfoque de pruebas automatizadas

Las pruebas automatizadas usan **GoogleTest `v1.18.0`** y **CTest** sobre los targets `arboris_core`, `arboris_layout`, `arboris_persistence` y módulos CLI/comandos (`arboris_tests`). En total el proyecto ejecuta **47 pruebas unitarias** distribuidas en 11 archivos bajo `tests/` (incluyendo `TreeHistoryTests`, `CommandParserTests`, `CliOptionsTests`, exportación `.svg`, métricas estructurales avanzadas, ruta desde la raíz y LCA), corriendo en ~1 segundo sin enlazar GLFW ni OpenGL.

### Comandos de ejecución

```bash
cmake -S . -B build -DARBORIS_BUILD_TESTS=ON
cmake --build build --target arboris_tests --parallel
ctest --test-dir build --output-on-failure
```

---

## 2. Catálogo de casos de prueba unitarios (`TC-01` a `TC-27`)

### Inserción, búsqueda y eliminación (ABB)

| ID | Caso de prueba | Entrada / Escenario | Resultado esperado |
| :--- | :--- | :--- | :--- |
| `TC-01` | Inserción en árbol vacío y orden ABB | Insertar `50, 30, 70, 20, 40` | Raíz `50`; In-orden `[20, 30, 40, 50, 70]` |
| `TC-02` | Rechazo de clave duplicada | Insertar `50, 30` y luego `30` | `ok == false`, error en español, `nodeCount == 2` |
| `TC-03` | Eliminación de nodo hoja | Eliminar `20` de `[50, 30, 70, 20]` | `nodeCount == 3`, `20` no existe en búsqueda |
| `TC-04` | Eliminación de nodo con un hijo | Eliminar `30` con único hijo `20` | `20` ocupa el lugar de `30` como hijo izq de `50` |
| `TC-05` | Eliminación de nodo con dos hijos | Eliminar `30` con hijos `20` y `40` | Reemplazo por sucesor in-orden (`40`), invariante ABB intacto |
| `TC-06` | Eliminación de la raíz y árbol de un nodo | Eliminar raíz con 2 hijos; luego vaciar árbol | Raíz actualizada correctamente; árbol vacío `height == 0` |

### Balanceo AVL y rotaciones

| ID | Caso de prueba | Entrada / Escenario | Resultado esperado |
| :--- | :--- | :--- | :--- |
| `TC-07` | Rotación simple derecha (`LL`) | Insertar `30, 20, 10` en modo AVL | Raíz `20`, hijos `10` y `30`, traza contiene `RotateLL` |
| `TC-08` | Rotación simple izquierda (`RR`) | Insertar `10, 20, 30` en modo AVL | Raíz `20`, hijos `10` y `30`, traza contiene `RotateRR` |
| `TC-09` | Rotación doble (`LR`) | Insertar `30, 10, 20` en modo AVL | Raíz `20`, hijos `10` y `30`, traza contiene `RotateLR` |
| `TC-10` | Rotación doble (`RL`) | Insertar `10, 30, 20` en modo AVL | Raíz `20`, hijos `10` y `30`, traza contiene `RotateRL` |
| `TC-11` | Rebalanceo múltiple tras eliminación AVL | Borrar hoja que propaga desequilibrio hasta la raíz | Todos los nodos cumplen `\|FE\| <= 1` tras eliminar |
| `TC-12` | Prueba de estrés AVL (1,000 operaciones) | 500 inserciones + 500 eliminaciones pseudoaleatorias | En cada paso: orden In-orden estricto y `\|FE\| <= 1` |

### Balanceo manual de ABB

| ID | Caso de prueba | Entrada / Escenario | Resultado esperado |
| :--- | :--- | :--- | :--- |
| `TC-13` | Balanceo de árbol degenerado | Insertar `1..15` en modo ABB y ejecutar `balance()` | `height == 4`, `isBalanced == true`, mismas 15 claves |
| `TC-14` | Balanceo de árbol vacío o unitario | Ejecutar `balance()` con `0` y `1` nodo | Operación segura sin punteros nulos ni fallos |

### Recorridos y búsquedas

| ID | Caso de prueba | Entrada / Escenario | Resultado esperado |
| :--- | :--- | :--- | :--- |
| `TC-15` | Recorrido Pre-orden | Árbol `[50, 30, 70, 20, 40]` | Secuencia exacta `[50, 30, 20, 40, 70]` |
| `TC-16` | Recorrido In-orden | Árbol `[50, 30, 70, 20, 40]` | Secuencia ascendente `[20, 30, 40, 50, 70]` |
| `TC-17` | Recorrido Post-orden | Árbol `[50, 30, 70, 20, 40]` | Secuencia exacta `[20, 40, 30, 70, 50]` |
| `TC-18` | Búsqueda por Anchura (BFS) | Árbol `[50, 30, 70, 20, 40, 60, 80]` | Orden por niveles `[50, 30, 70, 20, 40, 60, 80]` |
| `TC-19` | Búsqueda por Profundidad (DFS) | Árbol `[50, 30, 70, 20, 40]` | Secuencia LIFO válida con estado de pila en cada paso |
| `TC-20` | Búsqueda Binaria (existente / ausente) | Buscar `40` y buscar `99` | `40` encontrado en 3 comparaciones; `99` no encontrado |

### Validación de entradas y Layout 2D

| ID | Caso de prueba | Entrada / Escenario | Resultado esperado |
| :--- | :--- | :--- | :--- |
| `TC-21` | Sanitización de texto inválido | `""`, `"abc"`, `"12, x, 3"`, `"1000000"` | Rechazado con mensaje en español sin lanzar excepción no controlada |
| `TC-22` | Parseo de lote mixto válido | `"50, 25  75, -10"` | `DynamicArray<int>` `[50, 25, 75, -10]` |
| `TC-23` | No superposición horizontal en `TreeLayout` | Árbol con 50 nodos aleatorios | Ningún par de nodos tiene `|x1 - x2| < minNodeSpacingX` si comparten nivel |
| `TC-24` | Profundidad vertical monótona en `TreeLayout` | Todo par padre-hijo | Siempre `child.y > parent.y` con separación `levelSpacingY` |

### Estructuras de datos manuales (`TreeCore/Structures`)

| ID | Caso de prueba | Entrada / Escenario | Resultado esperado |
| :--- | :--- | :--- | :--- |
| `TC-25` | `DynamicArray<T>` | Inserciones hasta provocar múltiples redimensionamientos (`capacity *= 2`), copia profunda y movimiento | Tamaño, capacidad y elementos íntegros sin fugas ni doble liberación |
| `TC-26` | `LinkedQueue<T>` | `enqueue`/`dequeue` alternados y lectura en cola vacía | Estricto orden FIFO; consulta segura en cola vacía |
| `TC-27` | `LinkedStack<T>` | `push`/`pop` alternados y lectura en pila vacía | Estricto orden LIFO; consulta segura en pila vacía |

> **Verificación de memoria**: al compilar `arboris_tests` en Linux o macOS, se recomienda habilitar `-fsanitize=address,undefined` en modo Debug para certificar cero fugas de memoria en la gestión manual de punteros.

---

## 3. Protocolo de pruebas manuales de UI y multi-IDE

Antes de dar por cerrada una entrega académica o release, verificar manualmente:

- **`UI-01` Lienzo e interacción**: insertar 15 nodos, arrastrar el lienzo (*pan*), hacer *zoom* con la rueda, pulsar **Centrar vista** y verificar que los nodos se reacomodan sin solaparse.
- **`UI-02` Reproductor de animaciones**: ejecutar BFS y recorrer paso a paso con **Paso siguiente** y **Paso anterior**, comprobando que la cola FIFO inferior coincide con los nodos iluminados.
- **`UI-03` Cambio de tema y métricas**: alternar entre **Tema Oscuro** y **Tema Claro** verificando legibilidad de texto, `FE` y etiquetas de altura.
- **`UI-04` Presets y persistencia**: cargar un preset de rotación `LR` en modo ABB, observar el nodo rojo (`|FE| > 1`) y pulsar **Balancear árbol**.
- **`CLI-01` Argumentos de terminal**: ejecutar `arboris --help`, `arboris --version`, `arboris --debug` y comprobar códigos de salida ante flags inválidos (`exit 2`).
- **`IDE-01` Verificación en Code::Blocks**: abrir `Arboris.cbp`, compilar con `F9` y confirmar que el binario inicia correctamente la ventana gráfica.
