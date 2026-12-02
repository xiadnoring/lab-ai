#pragma once

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace app {

// a minimal json parser: objects, arrays, strings, numbers, bool, null
class JsonValue {
public:
    enum class Type {
        null,
        boolean,
        number,
        string,
        array,
        object
    };

    Type type = Type::null;
    double number = 0.0;
    bool boolean = false;
    std::string text;
    std::vector<JsonValue> array;
    std::vector<std::pair<std::string, JsonValue>> members;

    const JsonValue* find(const std::string& key) const {
        for (const auto& entry : members) {
            if (entry.first == key) {
                return &entry.second;
            }
        }
        return nullptr;
    }

    double as_number_or(double fallback) const {
        return type == Type::number ? number : fallback;
    }

    const std::string& as_string_or(const std::string& fallback) const {
        return type == Type::string ? text : fallback;
    }
};

// parsing returns an empty optional on any syntax error
std::optional<JsonValue> json_parse(const std::string& text);

} // namespace app
