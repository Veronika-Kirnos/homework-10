#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

struct Utf8Character {
    std::uint32_t codepoint;
    std::size_t length;
};

Utf8Character decode_utf8(std::string_view text);
