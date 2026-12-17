#ifndef ARBORIS_CLI_OPTIONS_HPP
#define ARBORIS_CLI_OPTIONS_HPP

#include <string>

namespace arboris {

struct CliOptions {
    bool showHelp = false;
    bool showVersion = false;
    bool debugMode = false;
    bool lightTheme = false;
    bool hasLoadFile = false;
    std::string loadFilePath;
    int exitCode = 0;
    std::string errorMessage;
};

CliOptions parseCliArguments(int argc, char* argv[]);
std::string buildHelpText();
std::string buildVersionText();

} // namespace arboris

#endif // ARBORIS_CLI_OPTIONS_HPP
