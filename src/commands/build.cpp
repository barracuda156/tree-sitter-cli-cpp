#include "commands.hpp"
#include "util.hpp"
#include <iostream>

namespace ts::commands {

int Build::execute() {
    // This parameter is accepted for CLI compatibility but not yet implemented
    (void)docker;

    fs::path parser_path = path.value_or(fs::current_path());
    fs::path src_dir = parser_path / "src";

    if (!fs::exists(src_dir)) {
        util::Logger::error("Source directory not found: " + src_dir.string());
        return 1;
    }

    std::string grammar_name = parser_path.filename().string();
    if (grammar_name.find("tree-sitter-") == 0) {
        grammar_name = grammar_name.substr(12);
    }

    fs::path output_dir = output.value_or(parser_path);
    fs::create_directories(output_dir);

    std::string lib_ext = wasm ? ".wasm" : ".so";
#ifdef __APPLE__
    if (!wasm) lib_ext = ".dylib";
#endif

    fs::path output_file = output_dir / ("tree-sitter-" + grammar_name + lib_ext);

    if (wasm) {
        util::Logger::error("WebAssembly compilation not yet implemented");
        return 1;
    }

    std::cout << "Compiling parser..." << std::endl;

    if (util::compile_parser(src_dir, output_file, debug)) {
        std::cout << "Compiled parser to: " << output_file << std::endl;
        return 0;
    }

    return 1;
}

}
