#include "util.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <cstdlib>
#include <algorithm>

using json = nlohmann::json;

namespace ts::util {

static std::string parse_color_name(const std::string& color) {
    static const std::map<std::string, std::string> color_map = {
        {"black", "\033[30m"},
        {"red", "\033[31m"},
        {"green", "\033[32m"},
        {"yellow", "\033[33m"},
        {"blue", "\033[34m"},
        {"magenta", "\033[35m"},
        {"cyan", "\033[36m"},
        {"white", "\033[37m"},
        {"brightblack", "\033[90m"},
        {"brightred", "\033[91m"},
        {"brightgreen", "\033[92m"},
        {"brightyellow", "\033[93m"},
        {"brightblue", "\033[94m"},
        {"brightmagenta", "\033[95m"},
        {"brightcyan", "\033[96m"},
        {"brightwhite", "\033[97m"},
    };

    if (color.empty()) {
        return "";
    }

    if (color[0] == '#' && color.length() == 7) {
        try {
            int r = std::stoi(color.substr(1, 2), nullptr, 16);
            int g = std::stoi(color.substr(3, 2), nullptr, 16);
            int b = std::stoi(color.substr(5, 2), nullptr, 16);
            return "\033[38;2;" + std::to_string(r) + ";" + std::to_string(g) + ";" + std::to_string(b) + "m";
        } catch (...) {
            return "";
        }
    }

    auto it = color_map.find(color);
    if (it != color_map.end()) {
        return it->second;
    }

    return "";
}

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

            if (j.contains("theme") && j["theme"].is_object()) {
                for (auto& [key, value] : j["theme"].items()) {
                    HighlightStyle style;

                    if (value.is_number_integer()) {
                        int color_num = value.get<int>();
                        style.color = "\033[38;5;" + std::to_string(color_num) + "m";
                    } else if (value.is_string()) {
                        std::string color_str = value.get<std::string>();
                        style.color = parse_color_name(color_str);
                    } else if (value.is_object()) {
                        if (value.contains("color")) {
                            if (value["color"].is_number_integer()) {
                                int color_num = value["color"].get<int>();
                                style.color = "\033[38;5;" + std::to_string(color_num) + "m";
                            } else if (value["color"].is_string()) {
                                std::string color_str = value["color"].get<std::string>();
                                style.color = parse_color_name(color_str);
                            }
                        }
                        if (value.contains("bold") && value["bold"].is_boolean()) {
                            style.bold = value["bold"].get<bool>();
                        }
                        if (value.contains("italic") && value["italic"].is_boolean()) {
                            style.italic = value["italic"].get<bool>();
                        }
                        if (value.contains("underline") && value["underline"].is_boolean()) {
                            style.underline = value["underline"].get<bool>();
                        }
                    }

                    config.theme[key] = style;
                }
            }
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
