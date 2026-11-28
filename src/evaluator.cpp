#include "value.h"

#include "syntax.h"

#include <algorithm>
#include <unordered_map>
#include <unordered_set>

namespace {

using Constants = std::unordered_map<std::string, Value::Pointer>;

std::string normalize_integer(std::string digits) {
    if (digits.front() == '+') {
        digits.erase(0, 1);
    }
    return digits == "-0" ? "0" : digits;
}

Value::Pointer resolve_constant(const Expression& expression, const Constants& constants) {
    const auto found = constants.find(expression.text);
    if (found == constants.end()) {
        throw SourceError(expression.position, "unknown constant '" + expression.text + "'");
    }
    return found->second;
}

Value::Pointer evaluate_value(const Expression& expression, const Constants& constants);

Value::Pointer evaluate_dictionary(const Expression& expression, const Constants& constants) {
    Value::Dictionary dictionary;
    std::unordered_set<std::string> keys;
    std::size_t depth = 1;
    for (const auto& field : expression.fields) {
        if (!keys.insert(field.name).second) {
            throw SourceError(field.position, "duplicate key '" + field.name + "'");
        }
        auto value = evaluate_value(field.expression, constants);
        depth = std::max(depth, value->dictionary_depth + 1);
        dictionary.emplace_back(field.name, std::move(value));
    }
    if (depth > maximum_nesting) {
        throw SourceError(expression.position, "expanded dictionary nesting exceeds "
            + std::to_string(maximum_nesting) + " levels");
    }
    return std::make_shared<Value>(Value{std::move(dictionary), depth});
}

Value::Pointer evaluate_value(const Expression& expression, const Constants& constants) {
    using Kind = Expression::Kind;
    switch (expression.kind) {
    case Kind::integer:
        return std::make_shared<Value>(Value{Integer{normalize_integer(expression.text)}});
    case Kind::text:
        return std::make_shared<Value>(Value{expression.text});
    case Kind::dictionary:
        return evaluate_dictionary(expression, constants);
    case Kind::reference:
        return resolve_constant(expression, constants);
    }
    throw std::logic_error("invalid expression kind");
}

}  // namespace

Value::Pointer evaluate_document(const Document& document) {
    Constants constants;
    for (const auto& binding : document.constants) {
        if (constants.find(binding.name) != constants.end()) {
            throw SourceError(binding.position, "duplicate constant '" + binding.name + "'");
        }
        constants.emplace(binding.name, evaluate_value(binding.expression, constants));
    }
    if (document.output) {
        return evaluate_value(*document.output, constants);
    }
    return std::make_shared<Value>(Value{Value::Dictionary{}, 1});
}
