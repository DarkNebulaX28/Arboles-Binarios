#ifndef ARBORIS_ACADEMIC_PRESETS_HPP
#define ARBORIS_ACADEMIC_PRESETS_HPP

#include "TreeCore/Events/AnimationEvents.hpp"
#include "TreeCore/Structures/DynamicArray.hpp"

#include <cstddef>
#include <string>

namespace arboris {

/// Arbol predefinido para demostraciones academicas de ABB y AVL.
struct TreePreset {
    std::string name;
    std::string description;
    TreeMode recommendedMode = TreeMode::StandardBST;
    DynamicArray<int> keys;
};

/// Retorna el catalogo oficial de presets academicos de Arboris.
DynamicArray<TreePreset> getAcademicPresets();

/// Genera hasta count claves enteras unicas en [minVal, maxVal].
DynamicArray<int> generateUniqueRandomKeys(std::size_t count,
                                           int minVal = 1,
                                           int maxVal = 999,
                                           unsigned int seed = 0);

} // namespace arboris

#endif // ARBORIS_ACADEMIC_PRESETS_HPP
