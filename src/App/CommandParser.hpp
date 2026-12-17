#ifndef ARBORIS_COMMAND_PARSER_HPP
#define ARBORIS_COMMAND_PARSER_HPP

#include <string>

namespace arboris {

enum class QuickCommandKind {
    Insert,
    Remove,
    SearchBinary,
    SearchBFS,
    SearchDFS,
    LcaPath,
    TraversePreOrder,
    TraverseInOrder,
    TraversePostOrder,
    ModeAVL,
    ModeABB,
    BalanceManual,
    GenerateRandom,
    Undo,
    Redo,
    ExportSvg,
    SaveFile,
    LoadFile,
    ToggleTheme,
    ToggleCompare,
    TogglePseudocode,
    CenterView,
    ClearTree,
    Invalid
};

struct ParsedCommand {
    QuickCommandKind kind = QuickCommandKind::Invalid;
    std::string argument;
    int firstInt = 0;
    int secondInt = 0;
    bool hasFirstInt = false;
    bool hasSecondInt = false;
    std::string errorMessage;
};

/// Parsea comandos rapidos escritos en la paleta Ctrl+K (ej. "ins 40, 20", "lca 10 30", "bfs 25").
ParsedCommand parseQuickCommand(const std::string& rawCommand);

} // namespace arboris

#endif // ARBORIS_COMMAND_PARSER_HPP
