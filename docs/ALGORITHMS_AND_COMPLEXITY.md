# Algoritmos y Complejidad — Arboris

Este documento especifica las definiciones matemáticas, el pseudocódigo, los casos borde y la complejidad temporal/espacial de todos los algoritmos implementados en **Arboris**.

---

## 1. Definiciones e invariantes

### Árbol Binario de Búsqueda (ABB)
Para todo nodo $n$ con clave $k$:
- Todas las claves del subárbol izquierdo de $n$ son estrictamente menores que $k$.
- Todas las claves del subárbol derecho de $n$ son estrictamente mayores que $k$.
- No se admiten claves duplicadas.

### Altura y Factor de Equilibrio (`FE`)
- $\text{altura}(\text{nullptr}) = 0$
- $\text{altura}(n) = 1 + \max(\text{altura}(n.\text{izq}), \text{altura}(n.\text{der}))$
- $\text{FE}(n) = \text{altura}(n.\text{izq}) - \text{altura}(n.\text{der})$

Un árbol cumple el **invariante AVL** si y solo si para todo nodo $n$ se verifica:

$$|\text{FE}(n)| \le 1$$

---

## 1.1 Estructuras auxiliares implementadas a mano

El núcleo de Arboris no utiliza contenedores de la biblioteca estándar (`<vector>`, `<queue>`, `<stack>`, etc.) ni librerías externas de grafos. Todas las estructuras de soporte se implementan manualmente en `TreeCore/Structures`:

| Estructura | Diseño interno | Complejidad clave |
| :--- | :--- | :--- |
| **`BinaryNode`** | `key`, `height`, `BinaryNode* left`, `BinaryNode* right` | Liberación recursiva $O(n)$ en el destructor del árbol |
| **`DynamicArray<T>`** | Arreglo contiguo con crecimiento geométrico (`capacity *= 2`) | `pushBack`: $O(1)$ amortizado; acceso por índice: $O(1)$ |
| **`LinkedQueue<T>`** | Lista simplemente enlazada con punteros `front` y `rear` | `enqueue` / `dequeue`: $O(1)$ estricto |
| **`LinkedStack<T>`** | Lista simplemente enlazada con puntero `top` | `push` / `pop`: $O(1)$ estricto |

---

## 2. Inserción y eliminación

### Inserción
1. Si la raíz es nula, crea el nuevo nodo como raíz (`InsertNode`).
2. Desciende comparando la clave nueva contra la clave del nodo actual (`CompareKey`).
3. Si la clave ya existe, cancela la operación, emite `HighlightFound` y retorna error legible sin duplicar el nodo.
4. Al alcanzar un puntero nulo, enlaza el nuevo nodo, actualiza alturas en el camino de regreso y:
   - En **Modo ABB**: marca cualquier ancestro con `|FE| > 1` mediante `ReportImbalance`.
   - En **Modo AVL**: aplica la rotación correspondiente (`LL`, `RR`, `LR`, `RL`) en el primer ancestro desequilibrado.

### Eliminación (3 casos)
1. Localiza el nodo objetivo $n$ descendiendo como en búsqueda binaria. Si no existe, retorna aviso sin modificar el árbol.
2. **Caso 1 — Nodo hoja**: se desvincula del padre y se libera (`MarkForRemoval`).
3. **Caso 2 — Un solo hijo**: el padre de $n$ pasa a apuntar al único hijo no nulo de $n$.
4. **Caso 3 — Dos hijos**: el usuario puede escoger entre el **menor de los mayores** (**sucesor in-orden**, nodo más a la izquierda del subárbol derecho) o el **mayor de los menores** (**predecesor in-orden**, nodo más a la derecha del subárbol izquierdo); se copia su clave en $n$ y se elimina recursivamente dicho nodo de reemplazo (que tendrá a lo sumo un hijo).
5. En el retorno hacia la raíz se recalculan alturas y, si el modo activo es **AVL**, se rebalancean todos los ancestros afectados (en eliminación AVL pueden ocurrir múltiples rotaciones hasta la raíz).

---

## 3. Rotaciones AVL (`LL`, `RR`, `LR`, `RL`)

Cuando un nodo $z$ queda con $|\text{FE}(z)| = 2$, se identifica uno de los cuatro casos clásicos:

### 3.1 Rotación Simple Derecha — Caso LL (`FE(z) = +2` y `FE(z.izq) >= 0`)

```mermaid
flowchart TD
    subgraph AntesLL["Antes (Desequilibrio LL)"]
        Z1["z (FE=+2)"] --> Y1["y (FE=+1)"]
        Z1 --> T4a["T4"]
        Y1 --> X1["x"]
        Y1 --> T3a["T3"]
    end

    subgraph DespuesLL["Después (Rotación Derecha)"]
        Y2["y (FE=0)"] --> X2["x"]
        Y2 --> Z2["z (FE=0)"]
        Z2 --> T3b["T3"]
        Z2 --> T4b["T4"]
    end
```

### 3.2 Rotación Simple Izquierda — Caso RR (`FE(z) = -2` y `FE(z.der) <= 0`)

```mermaid
flowchart TD
    subgraph AntesRR["Antes (Desequilibrio RR)"]
        Z1["z (FE=-2)"] --> T1a["T1"]
        Z1 --> Y1["y (FE=-1)"]
        Y1 --> T2a["T2"]
        Y1 --> X1["x"]
    end

    subgraph DespuesRR["Después (Rotación Izquierda)"]
        Y2["y (FE=0)"] --> Z2["z (FE=0)"]
        Y2 --> X2["x"]
        Z2 --> T1b["T1"]
        Z2 --> T2b["T2"]
    end
```

### 3.3 Rotación Doble Izquierda-Derecha — Caso LR (`FE(z) = +2` y `FE(z.izq) < 0`)

Se aplica rotación izquierda sobre `y = z.izq` (convierte el subárbol en caso LL) y luego rotación derecha sobre `z`.

```mermaid
flowchart TD
    subgraph AntesLR["Antes (Desequilibrio LR)"]
        Z1["z (FE=+2)"] --> Y1["y (FE=-1)"]
        Z1 --> T4a["T4"]
        Y1 --> T1a["T1"]
        Y1 --> X1["x"]
        X1 --> T2a["T2"]
        X1 --> T3a["T3"]
    end

    subgraph DespuesLR["Después (Izq en y, Der en z)"]
        X2["x (FE=0)"] --> Y2["y"]
        X2 --> Z2["z"]
        Y2 --> T1b["T1"]
        Y2 --> T2b["T2"]
        Z2 --> T3b["T3"]
        Z2 --> T4b["T4"]
    end
```

### 3.4 Rotación Doble Derecha-Izquierda — Caso RL (`FE(z) = -2` y `FE(z.der) > 0`)

Simétrica a `LR`: rotación derecha sobre `y = z.der`, seguida de rotación izquierda sobre `z`.

---

## 4. Balanceo manual de ABB (`O(n)`)

Cuando el usuario trabaja en **Modo ABB** y pulsa **Balancear árbol**, el árbol puede tener cualquier forma degenerada. Arboris aplica reconstrucción equilibrada mediante recorrido **In-orden**:

```text
función balancearABB(raíz):
    claves = DynamicArray<int>()
    recolectarInOrden(raíz, claves)       // Lista ordenada en O(n)
    retornar construirBalanceado(claves, 0, claves.tamaño() - 1)

función construirBalanceado(claves, inicio, fin):
    si inicio > fin: retornar nullptr
    medio = inicio + (fin - inicio) / 2
    nodo = nuevo Nodo(claves[medio])
    nodo.izq = construirBalanceado(claves, inicio, medio - 1)
    nodo.der = construirBalanceado(claves, medio + 1, fin)
    actualizarAltura(nodo)
    retornar nodo
```

> **Nota técnica**: Se eligió reconstrucción In-orden frente al algoritmo Day-Stout-Warren (DSW) porque garantiza altura mínima $\lceil \log_2(n+1) \rceil$ en un solo paso limpio, facilita animar la transición completa de coordenadas en `TreeLayout` y evita generar decenas de rotaciones intermedias difíciles de seguir visualmente cuando el usuario solo pide equilibrar el árbol completo.

---

## 5. Recorridos sistemáticos y búsquedas

### 5.1 Recorridos en profundidad
- **Pre-orden**: `visitar(n)` -> `preOrden(n.izq)` -> `preOrden(n.der)` *(útil para serializar/clonar la estructura exacta del árbol)*.
- **In-orden**: `inOrden(n.izq)` -> `visitar(n)` -> `inOrden(n.der)` *(produce las claves ordenadas ascendentemente)*.
- **Post-orden**: `postOrden(n.izq)` -> `postOrden(n.der)` -> `visitar(n)` *(útil para liberar memoria de abajo hacia arriba)*.

### 5.2 Búsqueda por Anchura (BFS)
Explora nivel por nivel usando la cola FIFO propia (`LinkedQueue<const BinaryNode*>`):

```text
función bfs(raíz, objetivoOpcional):
    si raíz == nullptr: retornar vacío
    cola.encolar(raíz)
    mientras cola no esté vacía:
        actual = cola.frente(); cola.desencolar()
        emitir Paso(VisitNode, actual.clave, frontera = snapshot(cola))
        si objetivoOpcional == actual.clave:
            emitir Paso(HighlightFound, actual.clave)
            retornar encontrado
        si actual.izq != nullptr: cola.encolar(actual.izq)
        si actual.der != nullptr: cola.encolar(actual.der)
```

### 5.3 Búsqueda por Profundidad (DFS) y Búsqueda Binaria (BST)
- **DFS general**: utiliza la pila LIFO propia (`LinkedStack<const BinaryNode*>`); apila primero el hijo derecho y luego el izquierdo para que el izquierdo se procese primero, mostrando el estado de la pila en cada paso.
- **Búsqueda Binaria (BST)**: aprovecha la propiedad de orden (`objetivo < actual.clave` va a la izquierda; `objetivo > actual.clave` va a la derecha) descartando la mitad del árbol en cada comparación.

---

## 6. Algoritmo de posicionamiento 2D (`TreeLayout`)

Para dibujar el árbol sin que los subárboles se superpongan, `TreeLayout` asigna coordenadas en dos pasadas sobre una instantánea del árbol:

1. **Pasada horizontal (In-orden)**: asigna a cada nodo un índice horizontal entero `slotX` incremental (`0, 1, 2, ..., n-1`) según su orden In-orden. Como ningún nodo en un ABB comparte coordenada In-orden con otro, **es matemáticamente imposible que dos nodos queden en la misma columna `X`**.
2. **Pasada vertical (Profundidad)**: asigna `y = depth * levelSpacingY` y `x = slotX * minNodeSpacingX`.
3. **Centrado**: traslada el árbol completo para que la raíz quede centrada respecto al ancho del lienzo y calcula el rectángulo envolvente (*bounding box*) para la función **Centrar vista**.

Este enfoque corre en $O(n)$ tiempo y $O(h)$ espacio de pila, y garantiza separación estricta incluso en árboles degenerados de gran altura.

---

## 7. Tabla comparativa de complejidad

Sea $n$ el número de nodos y $h$ la altura del árbol ($h = O(n)$ en el peor caso de ABB; $h = O(\log n)$ siempre en AVL):

| Operación | ABB (Promedio) | ABB (Peor caso) | AVL (Siempre) | Espacio auxiliar |
| :--- | :---: | :---: | :---: | :---: |
| **Inserción** | $O(\log n)$ | $O(n)$ | $O(\log n)$ | $O(h)$ |
| **Eliminación** | $O(\log n)$ | $O(n)$ | $O(\log n)$ | $O(h)$ |
| **Búsqueda Binaria (BST)** | $O(\log n)$ | $O(n)$ | $O(\log n)$ | $O(1)$ iterativa / $O(h)$ recursiva |
| **Balanceo manual (In-orden)** | $O(n)$ | $O(n)$ | N/A (ya balanceado) | $O(n)$ |
| **Recorridos (Pre / In / Post)** | $O(n)$ | $O(n)$ | $O(n)$ | $O(h)$ |
| **Búsqueda por Anchura (BFS)** | $O(n)$ | $O(n)$ | $O(n)$ | $O(n)$ (máximo ancho de nivel) |
| **Búsqueda por Profundidad (DFS)** | $O(n)$ | $O(n)$ | $O(n)$ | $O(h)$ |
| **Cálculo de Layout 2D** | $O(n)$ | $O(n)$ | $O(n)$ | $O(n)$ |
