#include "util.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <cstdlib>
#include <algorithm>

using json = nlohmann::json;

namespace ts::util {

Config Config::load() {
    Config config;

    const char* config_dir = std::getenv("TREE_SITTER_CONFIG");
    if (config_dir) {
        config.config_dir = config_dir;
    } else {
        const char* home = std::getenv("HOME");
        if (home) {
            config.config_dir = fs::path(home) / ".config" / "tree-sitter";
        }
    }

    if (!config.config_dir.empty() && fs::exists(config.config_dir / "config.json")) {
        try {
            std::ifstream file(config.config_dir / "config.json");
            json j = json::parse(file);
        } catch (const std::exception& e) {
            Logger::warn(std::string("Failed to parse config: ") + e.what());
        }
    }

    return config;
}

std::vector<fs::path> Config::get_parser_directories() const {
    std::vector<fs::path> dirs;
    std::vector<std::string> seen;

    auto add_if_new = [&](const fs::path& path) {
        std::string canonical = path.string();
        if (std::find(seen.begin(), seen.end(), canonical) == seen.end()) {
            dirs.push_back(path);
            seen.push_back(canonical);
        }
    };

    if (!config_dir.empty()) {
        fs::path parsers_dir = config_dir / "parsers";
        if (fs::exists(parsers_dir)) {
            add_if_new(parsers_dir);
        }
    }

    const char* env_path = std::getenv("TREE_SITTER_LIBDIR");
    if (env_path) {
        add_if_new(env_path);
    }

#ifdef DEFAULT_PARSER_DIR
    add_if_new(DEFAULT_PARSER_DIR);
#endif

    add_if_new("/usr/local/lib");
    add_if_new("/usr/lib");

    return dirs;
}

void Config::save() const {
    if (config_dir.empty()) return;

    fs::create_directories(config_dir);
    json j = json::object();

    std::ofstream file(config_dir / "config.json");
    file << j.dump(2) << std::endl;
}

}
