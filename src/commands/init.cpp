#include "commands.hpp"
#include "util.hpp"
#include <nlohmann/json.hpp>
#include <iostream>

using json = nlohmann::json;

namespace ts::commands {

int InitConfig::execute() {
    auto config = util::Config::load();

    if (config.config_dir.empty()) {
        util::Logger::error("Cannot determine config directory");
        return 1;
    }

    fs::create_directories(config.config_dir);

    fs::path config_file = config.config_dir / "config.json";

    if (fs::exists(config_file)) {
        std::cout << "Config file already exists at: " << config_file << std::endl;
        return 0;
    }

    util::write_file(config_file, util::TemplateFiles::get_default_config());
    std::cout << "Created config file at: " << config_file << std::endl;

    return 0;
}

int Init::execute() {
    fs::path target_path = grammar_path.value_or(fs::current_path());

    if (!fs::exists(target_path)) {
        fs::create_directories(target_path);
    }

    std::string grammar_name = target_path.filename().string();
    if (grammar_name.find("tree-sitter-") == 0) {
        grammar_name = grammar_name.substr(12);
    }

    std::cout << "Initializing grammar: " << grammar_name << std::endl;

    bool has_existing = fs::exists(target_path / "grammar.js");

    if (has_existing && !update) {
        std::cout << "Grammar already exists. Use --update to refresh template files." << std::endl;
        return 0;
    }

    if (util::TemplateFiles::initialize_grammar(target_path, grammar_name)) {
        std::cout << "Initialized grammar in: " << target_path << std::endl;
        return 0;
    }

    util::Logger::error("Failed to initialize grammar");
    return 1;
}

}
