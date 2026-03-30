#include "util.hpp"
#include <fstream>

namespace ts::util {

bool TemplateFiles::initialize_grammar(const fs::path& path, const std::string& name) {
    fs::create_directories(path);

    std::string grammar_content = R"(module.exports = grammar({
  name: ')" + name + R"(',

  rules: {
    source_file: $ => repeat($._statement),

    _statement: $ => choice(
      // Add your grammar rules here
    ),
  }
});
)";

    write_file(path / "grammar.js", grammar_content);

    std::string package_json = R"({
  "name": "tree-sitter-)" + name + R"(",
  "version": "0.0.1",
  "description": ")" + name + R"( grammar for tree-sitter",
  "main": "bindings/node",
  "types": "bindings/node",
  "repository": "https://github.com/tree-sitter/tree-sitter-)" + name + R"(",
  "license": "MIT",
  "tree-sitter": [
    {
      "scope": "source.)" + name + R"(",
      "file-types": [")" + name + R"("]
    }
  ]
}
)";

    write_file(path / "package.json", package_json);

    fs::create_directories(path / "test" / "corpus");
    std::string test_content = R"(==================
Simple test
==================

// Add test input here

---

(source_file)
)";

    write_file(path / "test" / "corpus" / "test.txt", test_content);

    return true;
}

std::string TemplateFiles::get_default_config() {
    return R"({
  "parser-directories": []
}
)";
}

std::string read_file(const fs::path& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file: " + path.string());
    }
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

void write_file(const fs::path& path, const std::string& content) {
    fs::create_directories(path.parent_path());
    std::ofstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to write file: " + path.string());
    }
    file << content;
}

bool compile_parser(const fs::path& src_dir, const fs::path& output_path, bool debug) {
    std::vector<std::string> sources;

    if (fs::exists(src_dir / "parser.c")) {
        sources.push_back((src_dir / "parser.c").string());
    }
    if (fs::exists(src_dir / "scanner.c")) {
        sources.push_back((src_dir / "scanner.c").string());
    }
    if (fs::exists(src_dir / "scanner.cc")) {
        sources.push_back((src_dir / "scanner.cc").string());
    }

    if (sources.empty()) {
        Logger::error("No parser sources found in " + src_dir.string());
        return false;
    }

    std::vector<std::string> args = {"cc"};

    if (debug) {
        args.push_back("-g");
        args.push_back("-O0");
    } else {
        args.push_back("-O3");
    }

    args.push_back("-shared");
    args.push_back("-fPIC");
    args.push_back("-I" + src_dir.string());

    for (const auto& src : sources) {
        args.push_back(src);
    }

    args.push_back("-o");
    args.push_back(output_path.string());

    auto result = Subprocess::run(args);

    if (result.exit_code != 0) {
        Logger::error("Compilation failed: " + result.stderr_output);
        return false;
    }

    return true;
}

std::string get_node_executable() {
    const char* runtime = std::getenv("TREE_SITTER_JS_RUNTIME");
    return runtime ? runtime : "node";
}

std::vector<std::string> split_string(const std::string& str, char delim) {
    std::vector<std::string> result;
    size_t start = 0;
    size_t end = str.find(delim);

    while (end != std::string::npos) {
        result.push_back(str.substr(start, end - start));
        start = end + 1;
        end = str.find(delim, start);
    }

    result.push_back(str.substr(start));
    return result;
}

}
