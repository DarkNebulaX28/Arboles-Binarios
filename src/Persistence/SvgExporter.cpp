#include "Persistence/SvgExporter.hpp"

#include "TreeLayout/TreeLayout.hpp"

#include <fstream>
#include <iomanip>
#include <string>

namespace arboris {

OperationResult<bool> exportTreeToSvg(const std::string& filePath,
                                      const BinarySearchTree& tree,
                                      bool darkTheme) {
    OperationResult<bool> result;
    if (tree.isEmpty()) {
        result.errorMessage =
            "El árbol está vacío. Inserta al menos un nodo antes de exportar a SVG.";
        return result;
    }
    if (filePath.empty()) {
        result.errorMessage = "Ingresa una ruta o nombre de archivo válido para exportar a SVG.";
        return result;
    }

    const TreeLayout layout(76.0f, 98.0f);
    const DynamicArray<FlatLayoutNode> nodes = layout.computeFlatLayout(tree.root());
    if (nodes.isEmpty()) {
        result.errorMessage = "No se pudo generar la geometría del árbol para SVG.";
        return result;
    }

    float minX = nodes[0].x;
    float maxX = nodes[0].x;
    float minY = nodes[0].y;
    float maxY = nodes[0].y;
    for (std::size_t i = 1; i < nodes.size(); ++i) {
        if (nodes[i].x < minX) {
            minX = nodes[i].x;
        }
        if (nodes[i].x > maxX) {
            maxX = nodes[i].x;
        }
        if (nodes[i].y < minY) {
            minY = nodes[i].y;
        }
        if (nodes[i].y > maxY) {
            maxY = nodes[i].y;
        }
    }

    constexpr float kPadX = 80.0f;
    constexpr float kPadTop = 88.0f;
    constexpr float kPadBottom = 72.0f;
    const float svgWidth = (maxX - minX) + kPadX * 2.0f;
    const float svgHeight = (maxY - minY) + kPadTop + kPadBottom;
    const float offsetX = -minX + kPadX;
    const float offsetY = -minY + kPadTop;

    std::ofstream out(filePath);
    if (!out.is_open()) {
        result.errorMessage =
            "No se pudo crear el archivo SVG '" + filePath + "'. Verifica los permisos.";
        return result;
    }

    const char* bgCol = darkTheme ? "#0C0D10" : "#FAF9F6";
    const char* dotCol = darkTheme ? "#22252C" : "#D8D3C7";
    const char* edgeCol = darkTheme ? "#353E3B" : "#C8C4BA";
    const char* nodeFill = darkTheme ? "#1B1D23" : "#FFFFFF";
    const char* nodeBorder = darkTheme ? "#10B981" : "#059669";
    const char* textPrimary = darkTheme ? "#E8EAEF" : "#14161A";
    const char* textSecondary = darkTheme ? "#8F98A3" : "#5B616E";
    const char* pillBg = darkTheme ? "#141519" : "#FFFFFF";
    const char* pillBorder = darkTheme ? "#2B3135" : "#DAD6CC";
    const char* dangerCol = "#FB7185";

    const TreeMetrics metrics = tree.metrics();

    out << std::fixed << std::setprecision(1);
    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << svgWidth << "\" height=\""
        << svgHeight << "\" viewBox=\"0 0 " << svgWidth << " " << svgHeight << "\">\n";
    out << "  <defs>\n";
    out << "    <pattern id=\"dotGrid\" width=\"24\" height=\"24\" patternUnits=\"userSpaceOnUse\">\n";
    out << "      <circle cx=\"12\" cy=\"12\" r=\"1.1\" fill=\"" << dotCol << "\" />\n";
    out << "    </pattern>\n";
    out << "  </defs>\n";
    out << "  <rect width=\"100%\" height=\"100%\" fill=\"" << bgCol << "\" />\n";
    out << "  <rect width=\"100%\" height=\"100%\" fill=\"url(#dotGrid)\" />\n";
    out << "  <text x=\"20\" y=\"28\" font-family=\"Consolas, monospace\" font-size=\"12\" fill=\""
        << textSecondary << "\">Arboris · "
        << (tree.mode() == TreeMode::AutoAVL ? "AVL Automático" : "ABB Manual") << " · "
        << metrics.nodeCount << " nodos · Altura " << metrics.height << "</text>\n";

    // Aristas Bezier cubicas
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        if (!nodes[i].hasParent) {
            continue;
        }
        const float px = nodes[i].parentX + offsetX;
        const float py = nodes[i].parentY + offsetY;
        const float cx = nodes[i].x + offsetX;
        const float cy = nodes[i].y + offsetY;
        const float dy = (cy - py) * 0.52f;
        out << "  <path d=\"M " << px << " " << py << " C " << px << " " << (py + dy) << ", "
            << cx << " " << (cy - dy) << ", " << cx << " " << cy << "\" fill=\"none\" stroke=\""
            << edgeCol << "\" stroke-width=\"1.8\" />\n";
    }

    // Nodos y pildoras h | FE
    for (std::size_t i = 0; i < nodes.size(); ++i) {
        const FlatLayoutNode& n = nodes[i];
        const float cx = n.x + offsetX;
        const float cy = n.y + offsetY;
        const bool imbalanced =
            (tree.mode() == TreeMode::StandardBST) &&
            (n.balanceFactorValue < -1 || n.balanceFactorValue > 1);
        const char* border = imbalanced ? dangerCol : nodeBorder;

        out << "  <circle cx=\"" << cx << "\" cy=\"" << cy << "\" r=\"23\" fill=\"" << nodeFill
            << "\" stroke=\"" << border << "\" stroke-width=\"2\" />\n";
        out << "  <text x=\"" << cx << "\" y=\"" << (cy + 5.0f)
            << "\" text-anchor=\"middle\" font-family=\"Consolas, monospace\" font-size=\"15\" "
               "font-weight=\"bold\" fill=\""
            << textPrimary << "\">" << n.key << "</text>\n";

        out << "  <rect x=\"" << (cx - 38.0f) << "\" y=\"" << (cy + 28.0f)
            << "\" width=\"76\" height=\"18\" rx=\"5\" fill=\"" << pillBg << "\" stroke=\""
            << (imbalanced ? dangerCol : pillBorder) << "\" stroke-width=\"1\" />\n";
        out << "  <text x=\"" << cx << "\" y=\"" << (cy + 40.5f)
            << "\" text-anchor=\"middle\" font-family=\"Consolas, monospace\" font-size=\"10.5\" "
               "fill=\""
            << (imbalanced ? dangerCol : textSecondary) << "\">h:" << n.height
            << " · FE:" << n.balanceFactorValue << "</text>\n";
    }

    out << "</svg>\n";

    if (!out.good()) {
        result.errorMessage = "Ocurrió un error al escribir el archivo SVG '" + filePath + "'.";
        return result;
    }

    result.ok = true;
    result.value = true;
    return result;
}

} // namespace arboris
