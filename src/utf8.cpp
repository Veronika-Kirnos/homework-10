#include "utf8.h"

Utf8Character decode_utf8(std::string_view text) {
    if (text.empty()) {
        return {};
    }
    const auto first = static_cast<unsigned char>(text.front());
    if (first < 0x80) {
        return {first, 1};
    }
    if (first < 0xC2 || first > 0xF4) {
        return {};
    }
    const std::size_t length = first < 0xE0 ? 2 : first < 0xF0 ? 3 : 4;
    if (text.size() < length) {
        return {};
    }
    constexpr unsigned char first_masks[] = {0, 0, 0x1F, 0x0F, 0x07};
    constexpr std::uint32_t minimums[] = {0, 0, 0x80, 0x800, 0x10000};
    std::uint32_t codepoint = first & first_masks[length];
    for (std::size_t i = 1; i < length; ++i) {
        const auto byte = static_cast<unsigned char>(text[i]);
        if ((byte & 0xC0) != 0x80) {
            return {};
        }
        codepoint = (codepoint << 6) | (byte & 0x3F);
    }
    if (codepoint < minimums[length] || codepoint > 0x10FFFF || (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
        return {};
    }
    return {codepoint, length};
}
