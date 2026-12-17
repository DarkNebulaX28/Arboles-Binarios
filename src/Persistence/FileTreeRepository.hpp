#ifndef ARBORIS_FILE_TREE_REPOSITORY_HPP
#define ARBORIS_FILE_TREE_REPOSITORY_HPP

#include "Persistence/ITreeRepository.hpp"
#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"

#include <string>

namespace arboris {

/// Adaptador de repositorio local usando el formato textual .arboris (ARBORIS_V1).
class FileTreeRepository final : public ITreeRepository {
public:
    OperationResult<bool> save(const std::string& filePath,
                               const SavedTreeData& data) const override;
    OperationResult<SavedTreeData> load(const std::string& filePath) const override;

    /// Serializa las claves en pre-orden para reconstruir exactamente la misma topologia.
    static SavedTreeData extractFromTree(const BinarySearchTree& tree);
};

} // namespace arboris

#endif // ARBORIS_FILE_TREE_REPOSITORY_HPP
