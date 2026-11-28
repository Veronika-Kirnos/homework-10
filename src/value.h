#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <variant>
#include <vector>

struct Document;

struct Integer {
    std::string digits;
};

struct Value {
    using Pointer = std::shared_ptr<const Value>;
    using Dictionary = std::vector<std::pair<std::string, Pointer>>;

    std::variant<Integer, std::string, Dictionary> data;
    std::size_t dictionary_depth = 0;
};

Value::Pointer evaluate_document(const Document& document);
