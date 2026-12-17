# Historial de Cambios — Arboris

Todos los cambios relevantes de este proyecto se documentan siguiendo el formato [Keep a Changelog](https://keepachangelog.com/es-ES/1.1.0/) y versionado semántico.

## [2.0.0] - 2026-12-16

### Agregado
- Historial **Deshacer / Rehacer** (`Ctrl+Z` / `Ctrl+Y`) implementado con `LinkedStack<HistorySnapshot>` propio (`TreeHistory`).
- **Comparador visual ABB vs AVL** en vista dividida simultánea con métricas comparativas de altura.
- **Ruta desde la raíz** y **Ancestro Común Más Bajo (LCA)** con resaltado de camino y distancia en aristas.
- **Menú contextual con clic derecho** en cualquier nodo (camino desde raíz, resaltar subárbol, métricas del subárbol y eliminar).
- **Pseudocódigo sincronizado** en vivo por cada paso de algoritmo y **Paleta de comandos rápida (`Ctrl+K`)**.
- **Exportación vectorial a SVG** (`.svg`) sin librerías externas, crecimiento animado nodo a nodo en lotes y métricas estructurales avanzadas (hojas, internos, altura mínima teórica, lleno, completo, degenerado).
- Notificaciones visuales de error (`ToastKind::Error`, `StepKind::NotFound`) ante búsquedas sin resultado, claves duplicadas o cualquier fallo.

## [1.2.0] - 2026-12-16

### Mejorado
- Rediseño integral basado en el sistema **Obsidian Precision** (Oscuro `#0C0D10` + Esmeralda `#10B981` + Ámbar `#FFB95F` + Cian `#2FD9F4`) y **Warm Alabaster** (Claro `#FAF9F6`), con fuentes Sans + Monoespaciadas.
- Íconos vectoriales propios (`UiIcons`) y controles con transiciones animadas (`underlineTabs`, `sidebarTabs` de 3 pestañas, `speedPillSelector`, botón circular con ambient glow, toasts flotantes y chips individuales de `Salida` y `Cola / Pila`).
- Lienzo 2D vivo con cámara exponencial suave, animación `easeOutBack` al crear nodos, ondas expansivas (`NodeRipple`), ambient glow en nodos activos y partícula luminosa viajera sobre curvas Bezier cúbicas.

## [1.1.0] - 2026-12-16

### Mejorado
- Renovación integral de la interfaz gráfica (`Visualization`) con jerarquía tipográfica múltiple (`FontSet`), tokens semánticos Oscuro/Claro con contraste WCAG AA y componentes reutilizables (`UiComponents`).
- Lienzo 2D modernizado con cuadrícula sutil de puntos, aristas en curvas Bezier cúbicas, sombras suaves en nodos, píldoras `h | FE`, arcos direccionales en pivotes AVL y tooltips al pasar el cursor.
- HUDs flotantes sobre el lienzo (píldoras de métricas, inspector de nodo seleccionado, barra de cámara `[- / 100% / + / Centrar]` y estado vacío interactivo), reproductor con barra de progreso, atajos de velocidad y atajos de teclado (`Espacio`, `Flechas`, `F`, `Supr`).
- Balanceo automático AVL activado por defecto al iniciar la aplicación y en los presets académicos.

## [1.0.0] - 2026-12-16

### Agregado
- Núcleo puro `arboris_core` en C++17 con estructuras manuales (`DynamicArray<T>`, `LinkedQueue<T>`, `LinkedStack<T>`, `BinaryNode`) bajo Regla de los 5 sin contenedores STL ni librerías de grafos.
- Árbol dual `BinarySearchTree` (ABB estándar y AVL automático) con inserción, eliminación de 3 casos y elección interactiva de reemplazo para dos hijos (**Menor de los mayores / Sucesor in-orden** o **Mayor de los menores / Predecesor in-orden**).
- Rotaciones AVL (`LL`, `RR`, `LR`, `RL`), balanceo manual en `O(n)` por reconstrucción In-orden, recorridos (`Pre-orden`, `In-orden`, `Post-orden`) y búsquedas (`Binaria`, `BFS` con `LinkedQueue`, `DFS` con `LinkedStack`).
- Motor `TreeLayout` en `O(n)` sin superposición con centrado de raíz y `InputValidator` con errores claros en español.
- Capa `arboris_persistence` con formato `.arboris`, 8 presets académicos y generador aleatorio sin duplicados.
- Interfaz gráfica completa en Dear ImGui + GLFW + OpenGL3 con 4 zonas, temas Oscuro/Claro, interpolación `easeOutCubic`, reproductor paso a paso (`0.25x`–`4.0x`) e inspección de nodos.
- Soporte CLI (`--help`, `--version`, `--debug`, `--verbose`, `--theme`, `--load`) y batería de 41 pruebas unitarias (`TC-01`–`TC-27` + persistencia, eliminación con predecesor y CLI) en GoogleTest.

## [Sin publicar]

### Cambiado
- Política de implementación 100% manual para todas las estructuras de datos del dominio (`BinaryNode`, `DynamicArray<T>`, `LinkedQueue<T>`, `LinkedStack<T>`), prohibiendo contenedores STL y librerías de grafos/árboles (`RNF-07`, `ADR-006`, `TC-25`–`TC-27`).
- Rediseño integral de [README.md](README.md) con estructura profesional de repositorio insignia, badges técnicos, secciones desplegables por sistema operativo y logotipo vectorial en [docs/assets/arboris-logo.svg](docs/assets/arboris-logo.svg).

### Agregado
- Planificación operativa del sprint de desarrollo (Lunes 07/12 – Jueves 10/12/2026) con desglose diario individual por integrante, asignación de ramas Git, criterios diarios y matriz de riesgos en [docs/DEVELOPMENT_PLAN.md](docs/DEVELOPMENT_PLAN.md).
- Documentación principal y guía paso a paso de instalación, compilación y ejecución en [README.md](README.md), incluyendo ficha académica oficial de la Universidad de las Fuerzas Armadas ESPE.
- Diseño de arquitectura en capas (*Screaming Architecture* + Hexagonal + Vertical Slice) y ADRs en [ARCHITECTURE.md](ARCHITECTURE.md).
- Especificación de requerimientos funcionales (`RF-01` a `RF-12`), no funcionales (`RNF-01` a `RNF-06`) y matriz de trazabilidad en [docs/REQUIREMENTS.md](docs/REQUIREMENTS.md).
- Especificación formal de algoritmos ABB/AVL, rotaciones (`LL`, `RR`, `LR`, `RL`), balanceo manual en `O(n)`, recorridos, BFS/DFS, layout 2D y tabla de complejidades en [docs/ALGORITHMS_AND_COMPLEXITY.md](docs/ALGORITHMS_AND_COMPLEXITY.md).
- Diseño visual UI/UX, paletas Oscuro/Claro, semántica de estados, animaciones y catálogo de errores en español en [docs/UI_UX_DESIGN.md](docs/UI_UX_DESIGN.md).
- Guía de configuración para Code::Blocks (Custom Makefile y compilación directa), VS Code, CLion, Visual Studio, Qt Creator y modo offline en [docs/IDE_SETUP_GUIDE.md](docs/IDE_SETUP_GUIDE.md).
- Estándares de desarrollo C++17, seguridad de entradas y Definition of Done en [docs/DEVELOPMENT_STANDARDS.md](docs/DEVELOPMENT_STANDARDS.md).
- Estrategia de pruebas unitarias (`TC-01` a `TC-24`) y pruebas manuales en [docs/TESTING_STRATEGY.md](docs/TESTING_STRATEGY.md).
- Guía de contribución y Conventional Commits en español en [CONTRIBUTING.md](CONTRIBUTING.md).
