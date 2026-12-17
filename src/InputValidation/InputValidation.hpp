#ifndef ARBORIS_INPUT_VALIDATION_HPP
#define ARBORIS_INPUT_VALIDATION_HPP

#include <string>
#include "TreeCore/Structures/DynamicArray.hpp"

namespace arboris {

struct ValidationResult {
    bool ok = false;
    int value = 0;
    std::string errorMessage;
};

struct BatchValidationResult {
    bool ok = false;
    DynamicArray<int> values;
    std::string errorMessage;
};

ValidationResult parseSingleInt(const std::string& text);
BatchValidationResult parseBatchInts(const std::string& text);
bool isValidRange(int value) noexcept;

constexpr int MIN_KEY = -999999;
constexpr int MAX_KEY = 999999;

} // namespace arboris

#endif // ARBORIS_INPUT_VALIDATION_HPP
