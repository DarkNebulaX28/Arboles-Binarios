# Diseño de Interfaz y Experiencia de Usuario (UI/UX) — Arboris

Este documento define la distribución visual, las paletas de color, los estados semánticos de nodos y aristas, las transiciones animadas y los mensajes de usuario de **Arboris**.

---

## 1. Estructura de la ventana principal

La interfaz utiliza **Dear ImGui** con un diseño fijo de cuatro zonas para que el lienzo del árbol siempre ocupe la mayor parte de la pantalla (resolución mínima recomendada `1280x720`):

```text
+----------------------------------------------------------------------------------+
| [Arboris]  Modo: (o) ABB  ( ) AVL   [Presets v]   [Tema: Oscuro/Claro]   [Ayuda] |
+-----------------------+----------------------------------------------------------+
| OPERACIONES           |                                                          |
| [ Valor / Lote      ] |                      ( 50 )                              |
| [Insertar] [Eliminar] |                      /    \                              |
|                       |                  ( 25 )  ( 75 )                          |
| BUSQUEDA              |                  /    \      \                           |
| [ Valor a buscar    ] |              ( 10 )  ( 30 )  ( 90 )                      |
| [Binaria] [BFS] [DFS] |                                                          |
|                       |                                                          |
| RECORRIDOS            |        Lienzo 2D Interactivo (Pan + Zoom)                |
| [Pre-orden][In-orden] |        - Arrastrar: mover cámara                         |
| [Post-orden]          |        - Rueda: zoom al cursor                           |
|                       |        - Clic en nodo: inspeccionar / seleccionar        |
| BALANCEO Y UTILIDADES |                                                          |
| [Balancear arbol]     |                                             [Centrar]    |
| [Aleatorio N=12]      |                                                          |
| [Guardar] [Cargar]    |  Métricas: Nodos: 6 | Altura: 3 | Estado: Balanceado     |
| [Limpiar]             |  Inspección: Nodo 25 | h=2 | FE=0 | Izq=10 | Der=30      |
+-----------------------+----------------------------------------------------------+
| REPRODUCTOR: [|<] [<] [Reproducir/Pausar] [>] [>|]  Velocidad: [1.0x]            |
| Paso 3/6: Visitando nodo 25 (FE=0) | Salida: [50, 25, 10, 30] | Cola/Pila: [75]  |
+----------------------------------------------------------------------------------+
```

---

## 2. Sistema visual y paletas de color

### Tema Oscuro — *Obsidian Precision* (Predeterminado)

| Elemento | Color HEX | Uso |
| :--- | :--- | :--- |
| Fondo de ventana y paneles | `#111318` | Barra superior, panel lateral (pestañas `Construir`, `Explorar`, `Archivo`) y reproductor |
| Fondo del lienzo 2D | `#0B0D11` | Área de dibujo con cuadrícula adaptativa de puntos |
| Texto principal | `#F1F5F9` | Etiquetas, claves y mensajes |
| Texto secundario | `#94A3B8` | Subtítulos, métricas `h` y `FE` |
| Nodo normal (relleno / borde) | `#1B202A` / `#475569` | Estado en reposo |
| Arista normal | `#334155` | Curva Bezier cúbica padre-hijo |
| Acento primario (UI) | `#10B981` | Botones principales, pestaña activa y modo AVL |

### Tema Claro — *Warm Alabaster*

| Elemento | Color HEX | Uso |
| :--- | :--- | :--- |
| Fondo de ventana y paneles | `#EFECE6` | Contenedores laterales y barras |
| Fondo del lienzo 2D | `#F7F5F0` | Área de dibujo con cuadrícula adaptativa |
| Texto principal | `#181A1F` | Etiquetas, claves y mensajes |
| Texto secundario | `#57534E` | Subtítulos, métricas `h` y `FE` |
| Nodo normal (relleno / borde) | `#FFFFFF` / `#CBD5E1` | Estado en reposo |
| Arista normal | `#CBD5E1` | Curva Bezier cúbica padre-hijo |
| Acento primario (UI) | `#059669` | Botones principales y modo activo |

### Tipografía y geometría del nodo
- **Fuente de interfaz**: `Roboto` / `Inter` (o fuente sans-serif del sistema / `ProggyClean` escalada a `16 px` si no hay fuente externa).
- **Radio base del nodo**: `24 px` (escalable con el zoom), borde `2.5 px`.
- **Etiqueta auxiliar**: debajo o encima del círculo se muestra `h:<altura> | FE:<valor>` en texto compacto (`12 px`).

---

## 3. Semántica de estados de nodos y aristas

Para garantizar accesibilidad (incluyendo usuarios con daltonismo), cada estado combina **color + grosor/doble anillo**:

| Estado | Color (Oscuro / Claro) | Indicador geométrico | Cuándo se aplica |
| :--- | :--- | :--- | :--- |
| **Normal** | `#1E293B` / `#F8FAFC` | Borde simple `2.5 px` | Nodo inactivo |
| **En evaluación / Comparando** | `#F59E0B` (Ámbar) | Anillo exterior pulsante | Comparación en inserción, búsqueda o recorrido |
| **Encontrado / Destino** | `#10B981` (Esmeralda) | Doble anillo sólido | Clave encontrada o nodo recién insertado |
| **En cola (BFS) / pila (DFS)** | `#06B6D4` (Cian) | Borde discontinuo o halo | Nodo esperando en frontera |
| **Visitado** | `#6366F1` (Índigo) | Borde sólido `3.0 px` | Nodo ya procesado en el recorrido |
| **Desequilibrado (`\|FE\| > 1`)** | `#EF4444` (Rojo) | Doble anillo de alerta | Nodo con desequilibrio en Modo ABB |
| **Pivote de rotación** | `#A855F7` (Violeta) | Halo violeta + flecha curva | Rotación `LL`, `RR`, `LR` o `RL` en curso |
| **Marcado para eliminar** | `#F43F5E` (Carmesí) | Borde grueso punteado | Nodo localizado antes de liberar/reemplazar |

---

## 4. Especificación de animaciones

- **Interpolación de posiciones**: cuando `TreeLayout` calcula nuevas coordenadas `(x, y)` tras una inserción, eliminación o rotación, cada nodo existente interpola suavemente desde su posición anterior hasta la nueva durante `320 ms` (ajustable por el multiplicador de velocidad `0.25x`–`4.0x`) usando curva `easeOutCubic`:

$$f(t) = 1 - (1 - t)^3, \quad t \in [0, 1]$$

- **Reproducción paso a paso**: mientras una traza de `AnimationStep` está en pausa, los botones **Paso anterior** y **Paso siguiente** permiten avanzar o retroceder estado por estado sin perder la secuencia acumulada.
- **Notificaciones flotantes (`Toast`)**: los errores de validación, duplicados, búsquedas sin resultado (`StepKind::NotFound`), fallos de archivo o SVG se muestran en un *toast* superior rojo (`ToastKind::Error`) con botón de cierre manual `×`.
- **Herramientas interactivas v2.0**: menú contextual con clic derecho sobre cualquier nodo, comparador dividido **ABB vs AVL**, paleta de comandos rápidos **`Ctrl+K`**, historial **Deshacer / Rehacer** (`Ctrl+Z` / `Ctrl+Y`) y panel lateral de **pseudocódigo sincronizado**.
- **Resaltado de aristas activas**: al descender de padre a hijo durante una búsqueda o comparación, la arista correspondiente cambia a color ámbar (`3.5 px`) durante ese paso.

---

## 5. Catálogo de mensajes de error en español

Todos los errores mostrados en la barra de estado o modal emergente siguen la regla **qué ocurrió + cómo solucionarlo** (nunca se muestran códigos internos ni *stack traces* en la UI):

| Escenario | Mensaje mostrado al usuario | Acción sugerida en el mismo mensaje |
| :--- | :--- | :--- |
| Campo vacío al insertar/buscar | `"Ingresa al menos un número entero antes de continuar."` | Escribir un valor numérico |
| Texto no numérico (`"12a"`) | `"El valor '12a' no es un número entero válido. Usa solo dígitos y signo opcional."` | Corregir el carácter inválido |
| Entero fuera de rango | `"El valor supera el rango permitido (-999999 a 999999)."` | Usar un número dentro del rango |
| Clave duplicada | `"El valor 42 ya existe en el árbol. No se permiten claves duplicadas."` | Ingresar un valor distinto |
| Eliminar clave inexistente | `"No se encontró el valor 99 en el árbol; no se realizaron cambios."` | Verificar claves visibles |
| Operación sobre árbol vacío | `"El árbol está vacío. Inserta al menos un nodo para ejecutar esta operación."` | Insertar un nodo o cargar un preset |
| Límite máximo de nodos | `"Se alcanzó el límite visual de 250 nodos para mantener la fluidez del lienzo."` | Limpiar o eliminar nodos |
| Error al abrir archivo | `"No se pudo leer el archivo seleccionado. Verifica que tenga formato .arboris válido."` | Revisar ruta o formato del archivo |
