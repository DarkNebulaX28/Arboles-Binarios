#ifndef ARBORIS_ITREE_REPOSITORY_HPP
#define ARBORIS_ITREE_REPOSITORY_HPP

#include "TreeCore/Events/AnimationEvents.hpp"
#include "TreeCore/Structures/DynamicArray.hpp"

#include <string>

namespace arboris {

struct SavedTreeData {
    TreeMode mode = TreeMode::StandardBST;
    DynamicArray<int> keys;
};

class ITreeRepository {
public:
    virtual ~ITreeRepository() = default;

    virtual OperationResult<bool> save(const std::string& filePath,
                                       const SavedTreeData& data) const = 0;
    virtual OperationResult<SavedTreeData> load(const std::string& filePath) const = 0;
};

}

#endif
