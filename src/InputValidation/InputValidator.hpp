#ifndef ARBORIS_INPUT_VALIDATOR_HPP
#define ARBORIS_INPUT_VALIDATOR_HPP

#include "TreeCore/Events/AnimationEvents.hpp"
#include "TreeCore/Structures/DynamicArray.hpp"

#include <cstddef>
#include <string>

namespace arboris {

inline constexpr int kMinKeyValue = -999999;
inline constexpr int kMaxKeyValue = 999999;
inline constexpr std::size_t kMaxVisualNodes = 250;

/// Verifica si una clave entera esta dentro del rango visual permitido [-999999, 999999].
bool isWithinKeyRange(int value) noexcept;

/// Parsea y valida un unico entero desde texto crudo; retorna error legible en espanol si falla.
OperationResult<int> parseSingleInteger(const std::string& rawInput);

/// Parsea un lote de enteros separados por comas, punto y coma o espacios.
OperationResult<DynamicArray<int>> parseIntegerBatch(const std::string& rawInput,
                                                     std::size_t maxItems = kMaxVisualNodes);

} // namespace arboris

#endif // ARBORIS_INPUT_VALIDATOR_HPP
