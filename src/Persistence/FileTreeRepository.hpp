#ifndef ARBORIS_FILE_TREE_REPOSITORY_HPP
#define ARBORIS_FILE_TREE_REPOSITORY_HPP

#include "Persistence/ITreeRepository.hpp"
#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"

#include <string>

namespace arboris {

class FileTreeRepository final : public ITreeRepository {
public:
    OperationResult<bool> save(const std::string& filePath,
                               const SavedTreeData& data) const override;
    OperationResult<SavedTreeData> load(const std::string& filePath) const override;

    static SavedTreeData extractFromTree(const BinarySearchTree& tree);
};

}

#endif
