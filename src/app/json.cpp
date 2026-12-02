#include "app/json.h"

namespace app {

namespace {

class JsonParser {
public:
    explicit JsonParser(const std::string& textRef) : text(textRef) {}

    std::optional<JsonValue> run() {
        skip_bom();
        skip_space();
        auto value = parse_value();
        if (!value) {
            return std::nullopt;
        }
        skip_space();
        if (position != text.size()) {
            return std::nullopt;
        }
        return value;
    }

private:
    void skip_bom() {
        if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF
            && static_cast<unsigned char>(text[1]) == 0xBB
            && static_cast<unsigned char>(text[2]) == 0xBF) {
            position = 3;
        }
    }

    void skip_space() {
        while (position < text.size()
               && (text[position] == ' ' || text[position] == '\t' || text[position] == '\n'
                   || text[position] == '\r')) {
            ++position;
        }
    }

    bool consume(char expected) {
        if (position < text.size() && text[position] == expected) {
            ++position;
            return true;
        }
        return false;
    }

    std::optional<JsonValue> parse_value() {
        if (position >= text.size()) {
            return std::nullopt;
        }
        const char current = text[position];
        if (current == '{') {
            return parse_object();
        }
        if (current == '[') {
            return parse_array();
        }
        if (current == '"') {
            return parse_string();
        }
        if (current == 't' || current == 'f') {
            return parse_boolean();
        }
        if (current == 'n') {
            return parse_null();
        }
        return parse_number();
    }

    std::optional<JsonValue> parse_object() {
        if (!consume('{')) {
            return std::nullopt;
        }
        JsonValue value;
        value.type = JsonValue::Type::object;
        skip_space();
        if (consume('}')) {
            return value;
        }
        while (true) {
            skip_space();
            auto key = parse_string();
            if (!key) {
                return std::nullopt;
            }
            skip_space();
            if (!consume(':')) {
                return std::nullopt;
            }
            skip_space();
            auto item = parse_value();
            if (!item) {
                return std::nullopt;
            }
            value.members.emplace_back(key->text, std::move(*item));
            skip_space();
            if (consume('}')) {
                return value;
            }
            if (!consume(',')) {
                return std::nullopt;
            }
        }
    }

    std::optional<JsonValue> parse_array() {
        if (!consume('[')) {
            return std::nullopt;
        }
        JsonValue value;
        value.type = JsonValue::Type::array;
        skip_space();
        if (consume(']')) {
            return value;
        }
        while (true) {
            skip_space();
            auto item = parse_value();
            if (!item) {
                return std::nullopt;
            }
            value.array.push_back(std::move(*item));
            skip_space();
            if (consume(']')) {
                return value;
            }
            if (!consume(',')) {
                return std::nullopt;
            }
        }
    }

    std::optional<JsonValue> parse_string() {
        if (!consume('"')) {
            return std::nullopt;
        }
        JsonValue value;
        value.type = JsonValue::Type::string;
        while (position < text.size()) {
            const char current = text[position];
            if (current == '"') {
                ++position;
                return value;
            }
            if (current == '\\') {
                ++position;
                if (position >= text.size()) {
                    return std::nullopt;
                }
                const char escaped = text[position];
                switch (escaped) {
                case '"':
                case '\\':
                case '/':
                    value.text.push_back(escaped);
                    break;
                case 'b':
                    value.text.push_back('\b');
                    break;
                case 'f':
                    value.text.push_back('\f');
                    break;
                case 'n':
                    value.text.push_back('\n');
                    break;
                case 'r':
                    value.text.push_back('\r');
                    break;
                case 't':
                    value.text.push_back('\t');
                    break;
                case 'u':
                    if (!append_unicode_escape(value.text)) {
                        return std::nullopt;
                    }
                    continue;
                default:
                    return std::nullopt;
                }
                ++position;
                continue;
            }
            value.text.push_back(current);
            ++position;
        }
        return std::nullopt;
    }

    bool append_unicode_escape(std::string& out) {
        // simplification: \uXXXX is added as is, cases contain ascii only
        if (position + 4 >= text.size()) {
            return false;
        }
        for (int i = 0; i < 4; ++i) {
            const char digit = text[position + 1 + i];
            if (!std::isxdigit(static_cast<unsigned char>(digit))) {
                return false;
            }
        }
        out.append(text.substr(position, 6));
        position += 5;
        return true;
    }

    std::optional<JsonValue> parse_boolean() {
        if (text.compare(position, 4, "true") == 0) {
            position += 4;
            JsonValue value;
            value.type = JsonValue::Type::boolean;
            value.boolean = true;
            return value;
        }
        if (text.compare(position, 5, "false") == 0) {
            position += 5;
            JsonValue value;
            value.type = JsonValue::Type::boolean;
            value.boolean = false;
            return value;
        }
        return std::nullopt;
    }

    std::optional<JsonValue> parse_null() {
        if (text.compare(position, 4, "null") == 0) {
            position += 4;
            return JsonValue{};
        }
        return std::nullopt;
    }

    std::optional<JsonValue> parse_number() {
        const char* begin = text.c_str() + position;
        char* end = nullptr;
        const double parsed = std::strtod(begin, &end);
        if (end == begin || !std::isfinite(parsed)) {
            return std::nullopt;
        }
        position += static_cast<std::size_t>(end - begin);
        JsonValue value;
        value.type = JsonValue::Type::number;
        value.number = parsed;
        return value;
    }

    const std::string& text;
    std::size_t position = 0;
};

} // namespace

std::optional<JsonValue> json_parse(const std::string& text) {
    JsonParser parser(text);
    return parser.run();
}

} // namespace app
