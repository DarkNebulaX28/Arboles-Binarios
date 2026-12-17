#ifndef ARBORIS_ITREE_REPOSITORY_HPP
#define ARBORIS_ITREE_REPOSITORY_HPP

#include "TreeCore/Events/AnimationEvents.hpp"
#include "TreeCore/Structures/DynamicArray.hpp"

#include <string>

namespace arboris {

/// Datos serializables de un arbol para persistencia local.
struct SavedTreeData {
    TreeMode mode = TreeMode::StandardBST;
    DynamicArray<int> keys;
};

/// Puerto de persistencia (Arquitectura Hexagonal) para guardar y cargar arboles.
class ITreeRepository {
public:
    virtual ~ITreeRepository() = default;

    virtual OperationResult<bool> save(const std::string& filePath,
                                       const SavedTreeData& data) const = 0;
    virtual OperationResult<SavedTreeData> load(const std::string& filePath) const = 0;
};

} // namespace arboris

#endif // ARBORIS_ITREE_REPOSITORY_HPP
