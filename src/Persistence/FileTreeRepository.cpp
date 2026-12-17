#include "Persistence/FileTreeRepository.hpp"

#include "InputValidation/InputValidator.hpp"

#include <fstream>
#include <string>

namespace arboris {

namespace {

std::string stripCarriageReturn(std::string line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line;
}

void collectPreOrder(const BinaryNode* node, DynamicArray<int>& outKeys) {
    if (node == nullptr) {
        return;
    }
    outKeys.pushBack(node->key);
    collectPreOrder(node->left, outKeys);
    collectPreOrder(node->right, outKeys);
}

} // namespace

OperationResult<bool> FileTreeRepository::save(const std::string& filePath,
                                               const SavedTreeData& data) const {
    OperationResult<bool> result;
    if (filePath.empty()) {
        result.errorMessage = "Ingresa una ruta o nombre de archivo válido para guardar el árbol.";
        return result;
    }

    std::ofstream out(filePath);
    if (!out.is_open()) {
        result.errorMessage =
            "No se pudo escribir en el archivo '" + filePath + "'. Verifica los permisos.";
        return result;
    }

    out << "ARBORIS_V1\n";
    out << "MODE=" << (data.mode == TreeMode::AutoAVL ? "AVL" : "BST") << "\n";
    out << "KEYS=";
    for (std::size_t i = 0; i < data.keys.size(); ++i) {
        if (i > 0) {
            out << ",";
        }
        out << data.keys[i];
    }
    out << "\n";

    if (!out.good()) {
        result.errorMessage = "Ocurrió un error de escritura al guardar '" + filePath + "'.";
        return result;
    }

    result.ok = true;
    result.value = true;
    return result;
}

OperationResult<SavedTreeData> FileTreeRepository::load(const std::string& filePath) const {
    OperationResult<SavedTreeData> result;
    if (filePath.empty()) {
        result.errorMessage =
            "No se pudo leer el archivo seleccionado. Verifica que tenga formato .arboris válido.";
        return result;
    }

    std::ifstream in(filePath);
    if (!in.is_open()) {
        result.errorMessage =
            "No se pudo leer el archivo seleccionado. Verifica que tenga formato .arboris válido.";
        return result;
    }

    std::string headerLine;
    std::string modeLine;
    std::string keysLine;
    if (!std::getline(in, headerLine) || !std::getline(in, modeLine) ||
        !std::getline(in, keysLine)) {
        result.errorMessage =
            "No se pudo leer el archivo seleccionado. Verifica que tenga formato .arboris válido.";
        return result;
    }

    headerLine = stripCarriageReturn(headerLine);
    modeLine = stripCarriageReturn(modeLine);
    keysLine = stripCarriageReturn(keysLine);

    if (headerLine != "ARBORIS_V1") {
        result.errorMessage =
            "No se pudo leer el archivo seleccionado. Verifica que tenga formato .arboris válido.";
        return result;
    }

    SavedTreeData data;
    if (modeLine == "MODE=AVL") {
        data.mode = TreeMode::AutoAVL;
    } else if (modeLine == "MODE=BST") {
        data.mode = TreeMode::StandardBST;
    } else {
        result.errorMessage =
            "No se pudo leer el archivo seleccionado. Verifica que tenga formato .arboris válido.";
        return result;
    }

    const std::string prefix = "KEYS=";
    if (keysLine.rfind(prefix, 0) != 0) {
        result.errorMessage =
            "No se pudo leer el archivo seleccionado. Verifica que tenga formato .arboris válido.";
        return result;
    }

    const std::string rawKeys = keysLine.substr(prefix.size());
    if (!rawKeys.empty()) {
        const OperationResult<DynamicArray<int>> parsed = parseIntegerBatch(rawKeys);
        if (!parsed.ok) {
            result.errorMessage = parsed.errorMessage;
            return result;
        }
        data.keys = parsed.value;
    }

    result.ok = true;
    result.value = data;
    return result;
}

SavedTreeData FileTreeRepository::extractFromTree(const BinarySearchTree& tree) {
    SavedTreeData data;
    data.mode = tree.mode();
    collectPreOrder(tree.root(), data.keys);
    return data;
}

} // namespace arboris
