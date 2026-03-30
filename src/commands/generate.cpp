#include "commands.hpp"
#include "util.hpp"
#include <nlohmann/json.hpp>
#include <iostream>

namespace ts::commands {

int Generate::execute() {
    // These parameters are accepted for CLI compatibility but not yet implemented
    (void)no_parser;
    (void)report_states_for_rule;

    fs::path grammar_file = grammar_path.value_or(fs::current_path() / "grammar.js");

    if (!fs::exists(grammar_file)) {
        util::Logger::error("Grammar file not found: " + grammar_file.string());
        return 1;
    }

    fs::path grammar_dir = grammar_file.parent_path();
    fs::path src_dir = output.value_or(grammar_dir / "src");

    // Use Node.js for parser generation
    if (log) {
        util::Logger::info("Using Node.js for parser generation");
    }

    std::string node_exe = js_runtime.value_or(util::get_node_executable());

    std::vector<std::string> args = {
        node_exe,
        "-e",
        R"(
const path = require('path');
const Grammar = require('tree-sitter-cli/dsl/grammar');
const generate = require('tree-sitter-cli/generate');

const grammarPath = process.argv[1];
const outputPath = process.argv[2];

delete require.cache[grammarPath];
const grammar = require(grammarPath);

generate(grammar, {
    output: outputPath,
    abi_version: )" + (abi_version.value_or("15")) + R"(
});
        )",
        grammar_file.string(),
        src_dir.string()
    };

    if (log) {
        util::Logger::info("Running: " + node_exe + " with grammar " + grammar_file.string());
    }

    auto result = util::Subprocess::run(args, grammar_dir);

    if (result.exit_code != 0) {
        util::Logger::error("Grammar generation failed");
        if (!result.stderr_output.empty()) {
            std::cerr << result.stderr_output << std::endl;
        }
        return 1;
    }

    if (log && !result.stdout_output.empty()) {
        std::cout << result.stdout_output << std::endl;
    }

    std::cout << "Generated parser in: " << src_dir << std::endl;

    if (json_summary) {
        std::cout << "{\"success\": true}" << std::endl;
    }

    return 0;
}

}
