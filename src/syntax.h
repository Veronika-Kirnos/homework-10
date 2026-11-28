#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

struct Position {
    std::size_t line;
    std::size_t column;
};

class SourceError : public std::runtime_error {
public:
    SourceError(Position position, const std::string& message)
        : std::runtime_error(message), position(position) {}

    Position position;
};

inline constexpr std::size_t maximum_nesting = 128;

struct Binding;

struct Expression {
    enum class Kind { integer, text, dictionary, reference };

    Kind kind;
    Position position;
    std::string text;
    std::vector<Binding> fields;
};

struct Binding {
    std::string name;
    Position position;
    Expression expression;
};

struct Document {
    std::vector<Binding> constants;
    std::optional<Expression> output;
};

Document parse_document(std::string_view source);
