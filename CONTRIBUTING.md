# Guía de Contribución — Arboris

Esta guía define el flujo de trabajo en Git, el formato de commits y los requisitos para enviar cambios a **Arboris**.

---

## 1. Flujo de ramas

No se trabaja directamente sobre `main`. Cada tarea parte de `main` usando uno de los siguientes prefijos:

- `feature/<nombre-corto>`: nuevas funcionalidades (ej. `feature/rotaciones-avl-animadas`).
- `bugfix/<nombre-corto>`: corrección de errores (ej. `bugfix/eliminacion-raiz-dos-hijos`).
- `docs/<nombre-corto>`: cambios exclusivos en documentación (ej. `docs/guia-codeblocks`).
- `test/<nombre-corto>`: adición o mejora de pruebas unitarias.

---

## 2. Formato de commits (Conventional Commits en español)

Todos los commits siguen la especificación **Conventional Commits** redactados en **español** y en modo imperativo:

```text
<tipo>(<alcance opcional>): <descripción corta en imperativo>
```

### Tipos permitidos

| Tipo | Uso |
| :--- | :--- |
| `feat` | Nueva funcionalidad visible o de dominio |
| `fix` | Corrección de un fallo |
| `docs` | Cambios en documentación (`README.md`, `docs/`, comentarios) |
| `style` | Formato de código (`clang-format`), espacios o llaves sin cambio lógico |
| `refactor` | Reestructuración interna sin cambiar comportamiento observable |
| `perf` | Mejora de rendimiento (por ejemplo, FPS del lienzo o layout) |
| `test` | Pruebas unitarias en `tests/` |
| `chore` | Mantenimiento de build (`CMakeLists.txt`, `Arboris.cbp`, `.gitignore`) |

### Alcances sugeridos
`core`, `avl`, `layout`, `ui`, `validation`, `persistence`, `cli`, `cmake`, `codeblocks`, `docs`, `tests`.

### Ejemplos válidos
- `feat(avl): implementar rotaciones dobles LR y RL con eventos de animación`
- `fix(core): corregir actualización de altura al eliminar nodo con dos hijos`
- `docs(codeblocks): detallar configuración de Custom Makefile con MinGW`
- `test(layout): agregar verificación de no superposición para 50 nodos`

### Ejemplos inválidos
- `cambios varios` *(sin tipo ni descripción clara)*
- `feat: added AVL rotations` *(mezcla inglés en la descripción)*

---

## 3. Checklist antes de abrir un Pull Request

- [ ] Tu rama está actualizada respecto a `main` y compila sin warnings (`-Wall -Wextra -Wpedantic`).
- [ ] Ejecutaste `ctest --test-dir build --output-on-failure` y todas las pruebas pasan.
- [ ] Aplicaste `clang-format` sobre los archivos modificados.
- [ ] `TreeCore` y `TreeLayout` no incluyen encabezados de Dear ImGui, GLFW ni OpenGL.
- [ ] Cumples todos los criterios de [docs/DEVELOPMENT_STANDARDS.md](docs/DEVELOPMENT_STANDARDS.md).
- [ ] Actualizaste [CHANGELOG.md](CHANGELOG.md) si el cambio agrega o modifica funcionalidades visibles.
