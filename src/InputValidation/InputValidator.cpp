#include "InputValidation/InputValidator.hpp"

#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <limits>

namespace arboris {

namespace {

bool isSeparator(char ch) noexcept {
    return ch == ',' || ch == ';' || std::isspace(static_cast<unsigned char>(ch)) != 0;
}

std::string trimWhitespace(const std::string& text) {
    std::size_t start = 0;
    while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start])) != 0) {
        ++start;
    }
    std::size_t end = text.size();
    while (end > start && std::isspace(static_cast<unsigned char>(text[end - 1])) != 0) {
        --end;
    }
    return text.substr(start, end - start);
}

bool tryParseStrictInt(const std::string& token, int& outValue, bool& outOutOfRange) noexcept {
    outOutOfRange = false;
    if (token.empty()) {
        return false;
    }

    std::size_t idx = 0;
    if (token[idx] == '+' || token[idx] == '-') {
        ++idx;
    }
    if (idx >= token.size()) {
        return false;
    }

    for (std::size_t i = idx; i < token.size(); ++i) {
        if (std::isdigit(static_cast<unsigned char>(token[i])) == 0) {
            return false;
        }
    }

    errno = 0;
    char* endPtr = nullptr;
    const long long parsed = std::strtoll(token.c_str(), &endPtr, 10);
    if (endPtr == token.c_str() || *endPtr != '\0') {
        return false;
    }
    if (errno == ERANGE || parsed < static_cast<long long>(std::numeric_limits<int>::min()) ||
        parsed > static_cast<long long>(std::numeric_limits<int>::max())) {
        outOutOfRange = true;
        return false;
    }

    const int intValue = static_cast<int>(parsed);
    if (!isWithinKeyRange(intValue)) {
        outOutOfRange = true;
        return false;
    }

    outValue = intValue;
    return true;
}

} // namespace

bool isWithinKeyRange(int value) noexcept {
    return value >= kMinKeyValue && value <= kMaxKeyValue;
}

OperationResult<int> parseSingleInteger(const std::string& rawInput) {
    OperationResult<int> result;
    const std::string token = trimWhitespace(rawInput);
    if (token.empty()) {
        result.errorMessage = "Ingresa al menos un número entero antes de continuar.";
        return result;
    }

    int parsed = 0;
    bool outOfRange = false;
    if (!tryParseStrictInt(token, parsed, outOfRange)) {
        if (outOfRange) {
            result.errorMessage = "El valor supera el rango permitido (-999999 a 999999).";
        } else {
            result.errorMessage = "El valor '" + token +
                                  "' no es un número entero válido. Usa solo dígitos y signo "
                                  "opcional.";
        }
        return result;
    }

    result.ok = true;
    result.value = parsed;
    return result;
}

OperationResult<DynamicArray<int>> parseIntegerBatch(const std::string& rawInput,
                                                     std::size_t maxItems) {
    OperationResult<DynamicArray<int>> result;
    DynamicArray<int> values;

    std::size_t i = 0;
    const std::size_t len = rawInput.size();
    while (i < len) {
        while (i < len && isSeparator(rawInput[i])) {
            ++i;
        }
        if (i >= len) {
            break;
        }

        const std::size_t start = i;
        while (i < len && !isSeparator(rawInput[i])) {
            ++i;
        }
        const std::string token = rawInput.substr(start, i - start);

        int parsed = 0;
        bool outOfRange = false;
        if (!tryParseStrictInt(token, parsed, outOfRange)) {
            if (outOfRange) {
                result.errorMessage = "El valor supera el rango permitido (-999999 a 999999).";
            } else {
                result.errorMessage = "El valor '" + token +
                                      "' no es un número entero válido. Usa solo dígitos y signo "
                                      "opcional.";
            }
            return result;
        }

        if (values.size() >= maxItems) {
            result.errorMessage =
                "Se alcanzó el límite visual de 250 nodos para mantener la fluidez del lienzo.";
            return result;
        }

        values.pushBack(parsed);
    }

    if (values.isEmpty()) {
        result.errorMessage = "Ingresa al menos un número entero antes de continuar.";
        return result;
    }

    result.ok = true;
    result.value = static_cast<DynamicArray<int>&&>(values);
    return result;
}

} // namespace arboris
