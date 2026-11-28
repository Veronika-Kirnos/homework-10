#include "syntax.h"

#include "grammar.h"

#include <peglib.h>

#include <any>
#include <memory>

namespace {

Position position_of(const peg::Ast& node) {
    return {node.line, node.column};
}

Binding read_binding(const peg::Ast& node);

Expression read_expression(const peg::Ast& value) {
    const auto& node = *value.nodes.at(0);
    using Kind = Expression::Kind;
    if (node.name == "Integer") {
        return {Kind::integer, position_of(node), node.token_to_string(), {}};
    }
    if (node.name == "Text") {
        return {Kind::text, position_of(node), node.token_to_string(), {}};
    }
    if (node.name == "Reference") {
        return {Kind::reference, position_of(node), node.token_to_string(), {}};
    }
    Expression dictionary{Kind::dictionary, position_of(node), {}, {}};
    for (const auto& field : node.nodes) {
        dictionary.fields.push_back(read_binding(*field));
    }
    return dictionary;
}

Binding read_binding(const peg::Ast& node) {
    const auto& name = *node.nodes.at(0);
    return {name.token_to_string(), position_of(name), read_expression(*node.nodes.at(1))};
}

void limit_nesting(peg::parser& parser, std::size_t& depth) {
    parser["Dictionary"].enter = [&](const peg::Context&, const char*, std::size_t, std::any&) { ++depth; };
    parser["Dictionary"].leave = [&](const peg::Context&, const char*, std::size_t, std::size_t,
                                    std::any&, std::any&) { --depth; };
    parser["Depth"].predicate = [&](const peg::SemanticValues&, const std::any&, std::string& message) {
        if (depth <= maximum_nesting) {
            return true;
        }
        message = "dictionary nesting exceeds " + std::to_string(maximum_nesting) + " levels";
        return false;
    };
}

Document read_document(const peg::Ast& root) {
    Document document;
    for (const auto& node : root.nodes) {
        if (node->name == "Declaration") {
            document.constants.push_back(read_binding(*node));
        } else {
            document.output = read_expression(*node);
        }
    }
    return document;
}

}  // namespace

Document parse_document(std::string_view source) {
    peg::parser parser(grammar);
    if (!parser) {
        throw std::logic_error("invalid internal grammar");
    }
    Position error_position{1, 1};
    std::string diagnostic = "invalid input";
    parser.set_logger([&](std::size_t line, std::size_t column, const std::string& message) {
        error_position = {line, column};
        diagnostic = message;
    });

    std::size_t depth = 0;
    limit_nesting(parser, depth);
    parser.enable_ast();
    std::shared_ptr<peg::Ast> root;
    if (!parser.parse(source, root)) {
        throw SourceError(error_position, diagnostic);
    }
    return read_document(*root);
}
