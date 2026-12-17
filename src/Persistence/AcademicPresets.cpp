#include "Persistence/AcademicPresets.hpp"

#include <random>

namespace arboris {

namespace {

TreePreset makePreset(const char* name,
                      const char* description,
                      TreeMode mode,
                      const int* values,
                      std::size_t count) {
    TreePreset preset;
    preset.name = name;
    preset.description = description;
    preset.recommendedMode = mode;
    preset.keys.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        preset.keys.pushBack(values[i]);
    }
    return preset;
}

bool containsValue(const DynamicArray<int>& values, int target) noexcept {
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (values[i] == target) {
            return true;
        }
    }
    return false;
}

} // namespace

DynamicArray<TreePreset> getAcademicPresets() {
    DynamicArray<TreePreset> presets;

    const int full7[] = {50, 25, 75, 12, 37, 62, 87};
    presets.pushBack(makePreset("Árbol completo (7 nodos)",
                                "Árbol perfectamente equilibrado de altura 3.",
                                TreeMode::AutoAVL,
                                full7,
                                7));

    const int degenerateRight[] = {10, 20, 30, 40, 50, 60, 70};
    presets.pushBack(makePreset("Degenerado derecho (balanceo automático AVL)",
                                "Secuencia ascendente rebalanceada automáticamente con rotaciones AVL.",
                                TreeMode::AutoAVL,
                                degenerateRight,
                                7));

    const int caseLL[] = {30, 20, 10};
    presets.pushBack(makePreset("Caso rotación simple LL",
                                "Desequilibrio izquierda-izquierda corregido automáticamente (LL).",
                                TreeMode::AutoAVL,
                                caseLL,
                                3));

    const int caseRR[] = {10, 20, 30};
    presets.pushBack(makePreset("Caso rotación simple RR",
                                "Desequilibrio derecha-derecha corregido automáticamente (RR).",
                                TreeMode::AutoAVL,
                                caseRR,
                                3));

    const int caseLR[] = {30, 10, 20};
    presets.pushBack(makePreset("Caso rotación doble LR",
                                "Desequilibrio izquierda-derecha corregido automáticamente (LR).",
                                TreeMode::AutoAVL,
                                caseLR,
                                3));

    const int caseRL[] = {10, 30, 20};
    presets.pushBack(makePreset("Caso rotación doble RL",
                                "Desequilibrio derecha-izquierda corregido automáticamente (RL).",
                                TreeMode::AutoAVL,
                                caseRL,
                                3));

    const int avl15[] = {50, 25, 75, 15, 35, 65, 85, 10, 20, 30, 40, 60, 70, 80, 90};
    presets.pushBack(makePreset("Árbol AVL balanceado (15 nodos)",
                                "Árbol de 4 niveles balanceado en modo AVL.",
                                TreeMode::AutoAVL,
                                avl15,
                                15));

    const int rootTwoChildren[] = {50, 30, 70, 20, 40, 60, 80, 55, 65};
    presets.pushBack(makePreset("Eliminación raíz (2 hijos)",
                                "Ideal para comparar sucesor (55) vs predecesor (40) en AVL.",
                                TreeMode::AutoAVL,
                                rootTwoChildren,
                                9));

    return presets;
}

DynamicArray<int> generateUniqueRandomKeys(std::size_t count,
                                           int minVal,
                                           int maxVal,
                                           unsigned int seed) {
    DynamicArray<int> keys;
    if (count == 0 || minVal > maxVal) {
        return keys;
    }

    const long long span = static_cast<long long>(maxVal) - static_cast<long long>(minVal) + 1LL;
    const std::size_t maxPossible = static_cast<std::size_t>(span);
    const std::size_t targetCount = (count < maxPossible) ? count : maxPossible;

    const unsigned int actualSeed = (seed != 0U) ? seed : std::random_device{}();
    std::mt19937 rng(actualSeed);
    std::uniform_int_distribution<int> dist(minVal, maxVal);

    keys.reserve(targetCount);
    while (keys.size() < targetCount) {
        const int candidate = dist(rng);
        if (!containsValue(keys, candidate)) {
            keys.pushBack(candidate);
        }
    }
    return keys;
}

} // namespace arboris
