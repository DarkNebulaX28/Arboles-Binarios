#ifndef ARBORIS_SVG_EXPORTER_HPP
#define ARBORIS_SVG_EXPORTER_HPP

#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"
#include "TreeCore/Events/AnimationEvents.hpp"

#include <string>

namespace arboris {

OperationResult<bool> exportTreeToSvg(const std::string& filePath,
                                      const BinarySearchTree& tree,
                                      bool darkTheme = true);

}

#endif
