#include "App/CliOptions.hpp"
#include "Persistence/FileTreeRepository.hpp"
#include "Visualization/ThemePalette.hpp"
#include "Visualization/WindowManager.hpp"

#include <iostream>

int main(int argc, char* argv[]) {
    const arboris::CliOptions options = arboris::parseCliArguments(argc, argv);
    if (options.exitCode != 0) {
        std::cerr << "Error: " << options.errorMessage << "\n";
        return options.exitCode;
    }

    if (options.showHelp) {
        std::cout << arboris::buildHelpText();
        return 0;
    }

    if (options.showVersion) {
        std::cout << arboris::buildVersionText();
        return 0;
    }

    const arboris::ThemeKind initialTheme =
        options.lightTheme ? arboris::ThemeKind::Light : arboris::ThemeKind::Dark;

    arboris::WindowManager app(
        1360, 820, "Arboris — Visualizador ABB / AVL (ESPE)", initialTheme, options.debugMode);

    if (options.hasLoadFile) {
        arboris::FileTreeRepository repository;
        const arboris::OperationResult<arboris::SavedTreeData> loaded =
            repository.load(options.loadFilePath);
        if (!loaded.ok) {
            std::cerr << "Error al cargar archivo: " << loaded.errorMessage << "\n";
            return 3;
        }
        app.loadTreeData(loaded.value, "Archivo cargado desde CLI: " + options.loadFilePath);
    }

    if (!app.initialize()) {
        std::cerr << "Error crítico al inicializar GLFW/OpenGL 3.2+.\n";
        return 1;
    }

    app.run();
    return 0;
}
