#include "commands.hpp"
#include "util.hpp"
#include <iostream>

namespace ts::commands {

int Complete::execute() {
    std::string bash_completion = R"(
_tree_sitter_completions() {
    local cur="${COMP_WORDS[COMP_CWORD]}"
    local commands="init-config init generate build test parse query highlight tags fuzz playground version dump-languages complete"
    COMPREPLY=($(compgen -W "${commands}" -- ${cur}))
}

complete -F _tree_sitter_completions tree-sitter
)";

    std::string zsh_completion = R"(
#compdef tree-sitter

_tree_sitter() {
    local commands=(
        'init-config:Generate default config file'
        'init:Initialize a grammar repository'
        'generate:Generate parser from grammar'
        'build:Compile parser'
        'test:Run parser tests'
        'parse:Parse files'
        'query:Execute queries'
        'highlight:Highlight files'
        'tags:Generate tags'
        'fuzz:Fuzz test parser'
        'playground:Start web playground'
        'version:Show/bump version'
        'dump-languages:List all parsers'
        'complete:Generate completions'
    )
    _describe 'command' commands
}

_tree_sitter
)";

    std::string fish_completion = R"(
complete -c tree-sitter -n "__fish_use_subcommand" -a "init-config" -d "Generate default config file"
complete -c tree-sitter -n "__fish_use_subcommand" -a "init" -d "Initialize a grammar repository"
complete -c tree-sitter -n "__fish_use_subcommand" -a "generate" -d "Generate parser from grammar"
complete -c tree-sitter -n "__fish_use_subcommand" -a "build" -d "Compile parser"
complete -c tree-sitter -n "__fish_use_subcommand" -a "test" -d "Run parser tests"
complete -c tree-sitter -n "__fish_use_subcommand" -a "parse" -d "Parse files"
complete -c tree-sitter -n "__fish_use_subcommand" -a "query" -d "Execute queries"
complete -c tree-sitter -n "__fish_use_subcommand" -a "highlight" -d "Highlight files"
complete -c tree-sitter -n "__fish_use_subcommand" -a "tags" -d "Generate tags"
complete -c tree-sitter -n "__fish_use_subcommand" -a "fuzz" -d "Fuzz test parser"
complete -c tree-sitter -n "__fish_use_subcommand" -a "playground" -d "Start web playground"
complete -c tree-sitter -n "__fish_use_subcommand" -a "version" -d "Show/bump version"
complete -c tree-sitter -n "__fish_use_subcommand" -a "dump-languages" -d "List all parsers"
complete -c tree-sitter -n "__fish_use_subcommand" -a "complete" -d "Generate completions"
)";

    if (shell == "bash") {
        std::cout << bash_completion << std::endl;
    } else if (shell == "zsh") {
        std::cout << zsh_completion << std::endl;
    } else if (shell == "fish") {
        std::cout << fish_completion << std::endl;
    } else {
        util::Logger::error("Unsupported shell: " + shell);
        util::Logger::info("Supported shells: bash, zsh, fish");
        return 1;
    }

    return 0;
}

int DumpLanguages::execute() {
    auto config = util::Config::load();
    auto languages = util::LanguageLoader::load_all(config);

    if (languages.empty()) {
        std::cout << "No languages found" << std::endl;
        return 0;
    }

    std::cout << "Installed language parsers:" << std::endl;

    for (const auto& lang : languages) {
        std::cout << "  " << lang.name << " (" << lang.path << ")" << std::endl;
        util::LanguageLoader::unload(const_cast<util::LanguageLoader::Language&>(lang));
    }

    return 0;
}

}
