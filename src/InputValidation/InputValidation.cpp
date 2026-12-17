#include "InputValidation/InputValidation.hpp"

#include <cctype>
#include <climits>

namespace arboris {

namespace {

std::string trim(const std::string& s) {
    std::size_t start = 0;
    std::size_t end = s.size();
    while (start < end && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

ValidationResult parseToken(const std::string& token) {
    ValidationResult result;

    if (token.empty()) {
        result.errorMessage = "La entrada está vacía. Ingrese un número entero.";
        return result;
    }

    std::size_t i = 0;
    bool negative = false;

    if (token[i] == '+' || token[i] == '-') {
        negative = (token[i] == '-');
        ++i;
        if (i == token.size()) {
            result.errorMessage = "El signo no está acompañado de dígitos.";
            return result;
        }
    }

    long long accumulator = 0;
    for (; i < token.size(); ++i) {
        const char c = token[i];
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            result.errorMessage = "Carácter inválido en la entrada: '" + std::string(1, c) +
                                  "'. Solo se permiten dígitos y signo opcional.";
            return result;
        }
        accumulator = accumulator * 10 + (c - '0');
        if (accumulator > static_cast<long long>(INT_MAX)) {
            result.errorMessage = "El valor excede los límites permitidos (" +
                                  std::to_string(MIN_KEY) + " a " +
                                  std::to_string(MAX_KEY) + ").";
            return result;
        }
    }

    if (negative) {
        accumulator = -accumulator;
    }

    if (accumulator < MIN_KEY || accumulator > MAX_KEY) {
        result.errorMessage = "Valor fuera de rango. Debe estar entre " +
                              std::to_string(MIN_KEY) + " y " +
                              std::to_string(MAX_KEY) + ".";
        return result;
    }

    result.ok = true;
    result.value = static_cast<int>(accumulator);
    return result;
}

} // namespace

bool isValidRange(int value) noexcept {
    return value >= MIN_KEY && value <= MAX_KEY;
}

ValidationResult parseSingleInt(const std::string& text) {
    return parseToken(trim(text));
}

BatchValidationResult parseBatchInts(const std::string& text) {
    BatchValidationResult result;
    const std::string trimmed = trim(text);

    if (trimmed.empty()) {
        result.errorMessage = "La lista de entrada está vacía. Ingrese al menos un número.";
        return result;
    }

    std::string current;
    bool hasToken = false;

    auto flushToken = [&]() -> bool {
        const std::string token = trim(current);
        current.clear();
        if (token.empty()) {
            return true;
        }
        const ValidationResult single = parseToken(token);
        if (!single.ok) {
            result.errorMessage = single.errorMessage;
            return false;
        }
        result.values.pushBack(single.value);
        hasToken = true;
        return true;
    };

    for (std::size_t i = 0; i < trimmed.size(); ++i) {
        const char c = trimmed[i];
        if (c == ',' || std::isspace(static_cast<unsigned char>(c))) {
            if (!flushToken()) {
                return result;
            }
        } else {
            current.push_back(c);
        }
    }

    if (!flushToken()) {
        return result;
    }

    if (!hasToken) {
        result.errorMessage = "No se encontraron números válidos en la entrada.";
        return result;
    }

    result.ok = true;
    return result;
}

} // namespace arboris
