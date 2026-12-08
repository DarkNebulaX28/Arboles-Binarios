#include "Visualization/WindowManager.hpp"

#include <iostream>

int main() {
    arboris::WindowManager app(1280, 720, "Arboris - ESPE");

    if (!app.initialize()) {
        std::cerr << "Error al inicializar GLFW/OpenGL\n";
        return 1;
    }

    app.run();

    return 0;
}
