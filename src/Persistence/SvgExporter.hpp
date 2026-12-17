#ifndef ARBORIS_SVG_EXPORTER_HPP
#define ARBORIS_SVG_EXPORTER_HPP

#include "TreeCore/BinarySearchTree/BinarySearchTree.hpp"
#include "TreeCore/Events/AnimationEvents.hpp"

#include <string>

namespace arboris {

/// Exporta el arbol actual a un archivo SVG vectorial con curvas Bezier y pildoras h | FE.
OperationResult<bool> exportTreeToSvg(const std::string& filePath,
                                      const BinarySearchTree& tree,
                                      bool darkTheme = true);

} // namespace arboris

#endif // ARBORIS_SVG_EXPORTER_HPP
