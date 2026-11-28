#include "syntax.h"
#include "utf8.h"
#include "value.h"
#include "yaml.h"

#include <filesystem>
#include <fstream>
#include <iostream>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace {

void validate_utf8(std::string_view text) {
    Position position{1, 1};
    while (!text.empty()) {
        const auto character = decode_utf8(text);
        if (character.length == 0) {
            throw SourceError(position, "invalid UTF-8");
        }
        if (character.codepoint == '\n') {
            ++position.line;
            position.column = 1;
        } else {
            ++position.column;
        }
        text.remove_prefix(character.length);
    }
}

std::string read_input(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("cannot open input file");
    }
    std::string source;
    char buffer[4096];
    while (input.read(buffer, sizeof(buffer)) || input.gcount() > 0) {
        source.append(buffer, static_cast<std::size_t>(input.gcount()));
    }
    if (input.bad() || !input.eof()) {
        throw std::runtime_error("cannot read input file");
    }
    constexpr std::string_view bom = "\xEF\xBB\xBF";
    if (source.compare(0, bom.size(), bom) == 0) {
        source.erase(0, bom.size());
    }
    validate_utf8(source);
    return source;
}

void print_usage(std::ostream& output) {
    output << "Usage: cfg10 --input <file>\n"
           << "  -i, --input <file>  Read a configuration and write YAML to stdout.\n"
           << "  -h, --help         Show this help.\n";
}

int translate(const std::filesystem::path& path) {
    try {
        const auto source = read_input(path);
        const auto value = evaluate_document(parse_document(source));
        write_yaml(std::cout, *value);
        if (!std::cout.flush()) {
            throw std::runtime_error("cannot write YAML to stdout");
        }
        return 0;
    } catch (const SourceError& error) {
        std::cerr << path.u8string() << ':' << error.position.line << ':' << error.position.column
                  << ": " << error.what() << '\n';
    } catch (const std::exception& error) {
        std::cerr << path.u8string() << ": " << error.what() << '\n';
    }
    return 1;
}

template <class Character>
int run(int argc, Character* argv[]) {
    if (argc > 1) {
        const std::filesystem::path option = argv[1];
        if (argc == 2 && (option == "-h" || option == "--help")) {
            print_usage(std::cout);
            return 0;
        }
        if (argc == 3 && (option == "-i" || option == "--input") && *argv[2] != 0) {
            return translate(argv[2]);
        }
    }
    print_usage(std::cerr);
    return 2;
}

}  // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t* argv[]) {
    _setmode(_fileno(stdout), _O_BINARY);
    return run(argc, argv);
}
#else
int main(int argc, char* argv[]) {
    return run(argc, argv);
}
#endif
