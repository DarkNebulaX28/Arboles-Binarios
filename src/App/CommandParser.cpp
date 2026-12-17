#include "App/CommandParser.hpp"

#include "InputValidation/InputValidator.hpp"

#include <cctype>

namespace arboris {

namespace {

std::string trim(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start])) != 0) {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1])) != 0) {
        --end;
    }
    return text.substr(start, end - start);
}

std::string toLowerAscii(std::string text) {
    for (std::size_t i = 0; i < text.size(); ++i) {
        text[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(text[i])));
    }
    return text;
}

} // namespace

ParsedCommand parseQuickCommand(const std::string& rawCommand) {
    ParsedCommand out;
    const std::string cleaned = trim(rawCommand);
    if (cleaned.empty()) {
        out.errorMessage = "Escribe un comando (ej: 'ins 40', 'bfs 25', 'lca 10 30', 'inorden').";
        return out;
    }

    std::size_t spacePos = 0;
    while (spacePos < cleaned.size() &&
           std::isspace(static_cast<unsigned char>(cleaned[spacePos])) == 0) {
        ++spacePos;
    }
    const std::string verb = toLowerAscii(cleaned.substr(0, spacePos));
    const std::string rest = (spacePos < cleaned.size()) ? trim(cleaned.substr(spacePos + 1)) : "";

    if (verb == "ins" || verb == "insertar" || verb == "add") {
        if (rest.empty()) {
            out.errorMessage = "Indica al menos una clave para insertar (ej: 'ins 50, 25').";
            return out;
        }
        out.kind = QuickCommandKind::Insert;
        out.argument = rest;
        return out;
    }

    if (verb == "del" || verb == "eliminar" || verb == "rm") {
        const OperationResult<int> val = parseSingleInteger(rest);
        if (!val.ok) {
            out.errorMessage = val.errorMessage;
            return out;
        }
        out.kind = QuickCommandKind::Remove;
        out.firstInt = val.value;
        out.hasFirstInt = true;
        return out;
    }

    if (verb == "buscar" || verb == "binaria" || verb == "bst") {
        const OperationResult<int> val = parseSingleInteger(rest);
        if (!val.ok) {
            out.errorMessage = val.errorMessage;
            return out;
        }
        out.kind = QuickCommandKind::SearchBinary;
        out.firstInt = val.value;
        out.hasFirstInt = true;
        return out;
    }

    if (verb == "bfs" || verb == "anchura") {
        out.kind = QuickCommandKind::SearchBFS;
        if (!rest.empty()) {
            const OperationResult<int> val = parseSingleInteger(rest);
            if (!val.ok) {
                out.errorMessage = val.errorMessage;
                out.kind = QuickCommandKind::Invalid;
                return out;
            }
            out.firstInt = val.value;
            out.hasFirstInt = true;
        }
        return out;
    }

    if (verb == "dfs" || verb == "profundidad") {
        out.kind = QuickCommandKind::SearchDFS;
        if (!rest.empty()) {
            const OperationResult<int> val = parseSingleInteger(rest);
            if (!val.ok) {
                out.errorMessage = val.errorMessage;
                out.kind = QuickCommandKind::Invalid;
                return out;
            }
            out.firstInt = val.value;
            out.hasFirstInt = true;
        }
        return out;
    }

    if (verb == "lca" || verb == "camino") {
        const OperationResult<DynamicArray<int>> pair = parseIntegerBatch(rest, 2);
        if (!pair.ok || pair.value.size() != 2U) {
            out.errorMessage = "Indica exactamente dos claves para LCA (ej: 'lca 10 30').";
            return out;
        }
        out.kind = QuickCommandKind::LcaPath;
        out.firstInt = pair.value[0];
        out.secondInt = pair.value[1];
        out.hasFirstInt = true;
        out.hasSecondInt = true;
        return out;
    }

    if (verb == "preorden" || verb == "pre") {
        out.kind = QuickCommandKind::TraversePreOrder;
        return out;
    }
    if (verb == "inorden" || verb == "in") {
        out.kind = QuickCommandKind::TraverseInOrder;
        return out;
    }
    if (verb == "postorden" || verb == "post") {
        out.kind = QuickCommandKind::TraversePostOrder;
        return out;
    }
    if (verb == "avl") {
        out.kind = QuickCommandKind::ModeAVL;
        return out;
    }
    if (verb == "abb" || verb == "bst_mode") {
        out.kind = QuickCommandKind::ModeABB;
        return out;
    }
    if (verb == "balancear" || verb == "bal") {
        out.kind = QuickCommandKind::BalanceManual;
        return out;
    }
    if (verb == "aleatorio" || verb == "rand") {
        out.kind = QuickCommandKind::GenerateRandom;
        if (!rest.empty()) {
            const OperationResult<int> val = parseSingleInteger(rest);
            if (!val.ok || val.value < 1 || val.value > 50) {
                out.errorMessage = "La cantidad aleatoria debe estar entre 1 y 50.";
                out.kind = QuickCommandKind::Invalid;
                return out;
            }
            out.firstInt = val.value;
            out.hasFirstInt = true;
        }
        return out;
    }
    if (verb == "deshacer" || verb == "undo") {
        out.kind = QuickCommandKind::Undo;
        return out;
    }
    if (verb == "rehacer" || verb == "redo") {
        out.kind = QuickCommandKind::Redo;
        return out;
    }
    if (verb == "svg" || verb == "exportar") {
        out.kind = QuickCommandKind::ExportSvg;
        out.argument = rest.empty() ? "arbol.svg" : rest;
        return out;
    }
    if (verb == "guardar" || verb == "save") {
        out.kind = QuickCommandKind::SaveFile;
        out.argument = rest.empty() ? "mi_arbol.arboris" : rest;
        return out;
    }
    if (verb == "cargar" || verb == "load") {
        out.kind = QuickCommandKind::LoadFile;
        out.argument = rest.empty() ? "mi_arbol.arboris" : rest;
        return out;
    }
    if (verb == "tema" || verb == "theme") {
        out.kind = QuickCommandKind::ToggleTheme;
        return out;
    }
    if (verb == "comparar" || verb == "split") {
        out.kind = QuickCommandKind::ToggleCompare;
        return out;
    }
    if (verb == "pseudocodigo" || verb == "codigo") {
        out.kind = QuickCommandKind::TogglePseudocode;
        return out;
    }
    if (verb == "centrar" || verb == "center") {
        out.kind = QuickCommandKind::CenterView;
        return out;
    }
    if (verb == "limpiar" || verb == "clear") {
        out.kind = QuickCommandKind::ClearTree;
        return out;
    }

    out.errorMessage = "Comando desconocido '" + verb +
                       "'. Prueba: ins, del, buscar, bfs, dfs, lca, inorden, svg, deshacer.";
    return out;
}

} // namespace arboris
