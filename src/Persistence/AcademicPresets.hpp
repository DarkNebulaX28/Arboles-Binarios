#ifndef ARBORIS_ACADEMIC_PRESETS_HPP
#define ARBORIS_ACADEMIC_PRESETS_HPP

#include "TreeCore/Events/AnimationEvents.hpp"
#include "TreeCore/Structures/DynamicArray.hpp"

#include <cstddef>
#include <string>

namespace arboris {

struct TreePreset {
    std::string name;
    std::string description;
    TreeMode recommendedMode = TreeMode::StandardBST;
    DynamicArray<int> keys;
};

DynamicArray<TreePreset> getAcademicPresets();

DynamicArray<int> generateUniqueRandomKeys(std::size_t count,
                                           int minVal = 1,
                                           int maxVal = 999,
                                           unsigned int seed = 0);

}

#endif
