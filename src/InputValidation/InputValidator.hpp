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

bool isWithinKeyRange(int value) noexcept;

OperationResult<int> parseSingleInteger(const std::string& rawInput);

OperationResult<DynamicArray<int>> parseIntegerBatch(const std::string& rawInput,
                                                     std::size_t maxItems = kMaxVisualNodes);

}

#endif
