#include "App/CliOptions.hpp"

#include <string>

namespace arboris {

CliOptions parseCliArguments(int argc, char* argv[]) {
    CliOptions options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            options.showHelp = true;
        } else if (arg == "-v" || arg == "--version") {
            options.showVersion = true;
        } else if (arg == "--debug" || arg == "--verbose") {
            options.debugMode = true;
        } else if (arg == "--theme") {
            if (i + 1 >= argc) {
                options.exitCode = 2;
                options.errorMessage =
                    "Falta el valor para '--theme'. Usa 'dark' o 'light'.";
                return options;
            }
            const std::string themeValue = argv[++i];
            if (themeValue == "light") {
                options.lightTheme = true;
            } else if (themeValue == "dark") {
                options.lightTheme = false;
            } else {
                options.exitCode = 2;
                options.errorMessage = "Tema inválido '" + themeValue +
                                       "'. Valores permitidos: 'dark' o 'light'.";
                return options;
            }
        } else if (arg == "--load") {
            if (i + 1 >= argc) {
                options.exitCode = 2;
                options.errorMessage =
                    "Falta la ruta del archivo para '--load <archivo>'.";
                return options;
            }
            options.hasLoadFile = true;
            options.loadFilePath = argv[++i];
        } else {
            options.exitCode = 2;
            options.errorMessage = "Argumento desconocido '" + arg +
                                   "'. Usa '--help' para ver las opciones disponibles.";
            return options;
        }
    }
    return options;
}

std::string buildHelpText() {
    return "Arboris - Visualizador Interactivo de Arboles Binarios (ABB / AVL)\n"
           "Uso: arboris [opciones]\n\n"
           "Opciones:\n"
           "  -h, --help            Muestra esta ayuda y termina.\n"
           "  -v, --version         Muestra la version de Arboris y el estandar C++.\n"
           "  --debug, --verbose    Imprime trazas de depuracion en stderr.\n"
           "  --theme <dark|light>  Inicia la interfaz en tema oscuro (default) o claro.\n"
           "  --load <archivo>      Carga un archivo .arboris al iniciar.\n";
}

std::string buildVersionText() {
    return "Arboris v1.2.0 (C++17 | ABB + AVL | Dear ImGui + GLFW + OpenGL3)\n";
}

} // namespace arboris
