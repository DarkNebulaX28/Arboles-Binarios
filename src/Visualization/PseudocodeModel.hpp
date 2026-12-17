#ifndef ARBORIS_PSEUDOCODE_MODEL_HPP
#define ARBORIS_PSEUDOCODE_MODEL_HPP

#include "TreeCore/Events/AnimationEvents.hpp"
#include "TreeCore/Structures/DynamicArray.hpp"

#include <string>

namespace arboris {

struct PseudocodeView {
    std::string title;
    std::string complexity;
    DynamicArray<std::string> lines;
    int activeLine = -1;
};

/// Genera el pseudocodigo y la linea resaltada correspondiente al AnimationStep actual.
PseudocodeView buildPseudocodeForStep(const std::string& operationTitle,
                                        const AnimationStep* step);

} // namespace arboris

#endif // ARBORIS_PSEUDOCODE_MODEL_HPP
