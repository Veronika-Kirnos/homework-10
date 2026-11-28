#include "yaml.h"

#include "utf8.h"
#include "value.h"

#include <ostream>

namespace {

bool needs_hex_escape(std::uint32_t codepoint) {
    return codepoint < 0x20 || (codepoint >= 0x7F && codepoint <= 0x9F)
        || codepoint == 0x2028 || codepoint == 0x2029 || codepoint == 0xFEFF
        || codepoint == 0xFFFE || codepoint == 0xFFFF;
}

void write_hex_escape(std::ostream& output, std::uint32_t codepoint) {
    constexpr char hex[] = "0123456789ABCDEF";
    const bool short_escape = codepoint <= 0xFF;
    output << (short_escape ? "\\x" : "\\u");
    for (int shift = short_escape ? 4 : 12; shift >= 0; shift -= 4) {
        output.put(hex[(codepoint >> shift) & 0xF]);
    }
}

void write_quoted(std::ostream& output, std::string_view text) {
    output.put('"');
    while (!text.empty()) {
        const auto character = decode_utf8(text);
        switch (character.codepoint) {
        case '"': output << "\\\""; break;
        case '\\': output << "\\\\"; break;
        case '\r': output << "\\r"; break;
        case '\n': output << "\\n"; break;
        case '\t': output << "\\t"; break;
        default:
            if (needs_hex_escape(character.codepoint)) {
                write_hex_escape(output, character.codepoint);
            } else {
                output << text.substr(0, character.length);
            }
        }
        text.remove_prefix(character.length);
    }
    output.put('"');
}

const Value::Dictionary* block_dictionary(const Value& value) {
    const auto* dictionary = std::get_if<Value::Dictionary>(&value.data);
    return dictionary && !dictionary->empty() ? dictionary : nullptr;
}

void write_inline(std::ostream& output, const Value& value) {
    if (const auto* integer = std::get_if<Integer>(&value.data)) {
        output << integer->digits;
    } else if (const auto* text = std::get_if<std::string>(&value.data)) {
        write_quoted(output, *text);
    } else {
        output << "{}";
    }
}

void write_key(std::ostream& output, std::string_view key, std::string_view leading_spaces) {
    constexpr std::size_t implicit_key_limit = 1024;
    constexpr std::size_t quote_count = 2;
    output << leading_spaces;
    if (key.size() + quote_count > implicit_key_limit) {
        output << "? ";
        write_quoted(output, key);
        output << '\n' << leading_spaces;
    } else {
        write_quoted(output, key);
    }
    output.put(':');
}

void write_dictionary(std::ostream& output, const Value::Dictionary& dictionary, std::size_t indent) {
    const std::string leading_spaces(indent, ' ');
    for (const auto& [key, value] : dictionary) {
        write_key(output, key, leading_spaces);
        if (const auto* nested = block_dictionary(*value)) {
            output.put('\n');
            write_dictionary(output, *nested, indent + 2);
        } else {
            output.put(' ');
            write_inline(output, *value);
            output.put('\n');
        }
    }
}

}  // namespace

void write_yaml(std::ostream& output, const Value& value) {
    if (const auto* dictionary = block_dictionary(value)) {
        write_dictionary(output, *dictionary, 0);
    } else {
        write_inline(output, value);
        output.put('\n');
    }
}
