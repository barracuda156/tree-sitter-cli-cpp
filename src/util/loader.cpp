#include "util.hpp"
#include <dlfcn.h>
#include <vector>

namespace ts::util {

std::optional<LanguageLoader::Language> LanguageLoader::load(const std::string& name, const fs::path& path) {
    std::vector<fs::path> search_paths;

    if (!path.empty()) {
        search_paths.push_back(path);
    }

    std::vector<std::string> possible_names = {
        "tree-sitter-" + name + ".so",
        "libtree-sitter-" + name + ".so",
        "tree-sitter-" + name + ".dylib",
        "libtree-sitter-" + name + ".dylib",
    };

    for (const auto& search_path : search_paths) {
        for (const auto& lib_name : possible_names) {
            fs::path lib_path = search_path / lib_name;

            if (!fs::exists(lib_path)) continue;

            void* handle = dlopen(lib_path.c_str(), RTLD_NOW | RTLD_LOCAL);
            if (!handle) {
                Logger::debug(std::string("Failed to load ") + lib_path.string() + ": " + dlerror());
                continue;
            }

            std::string symbol_name = "tree_sitter_" + name;
            for (char& c : symbol_name) {
                if (c == '-') c = '_';
            }

            auto lang_fn = reinterpret_cast<const TSLanguage* (*)()>(dlsym(handle, symbol_name.c_str()));
            if (!lang_fn) {
                Logger::debug(std::string("Symbol not found: ") + symbol_name);
                dlclose(handle);
                continue;
            }

            Language lang;
            lang.handle = handle;
            lang.language = lang_fn();
            lang.name = name;
            lang.path = lib_path;

            return lang;
        }
    }

    return std::nullopt;
}

std::optional<LanguageLoader::Language> LanguageLoader::load_from_config(const std::string& name, const Config& config) {
    auto dirs = config.get_parser_directories();

    for (const auto& dir : dirs) {
        if (auto lang = load(name, dir)) {
            return lang;
        }
    }

    return std::nullopt;
}

std::vector<LanguageLoader::Language> LanguageLoader::load_all(const Config& config) {
    std::vector<Language> languages;
    auto dirs = config.get_parser_directories();

    for (const auto& dir : dirs) {
        if (!fs::exists(dir) || !fs::is_directory(dir)) continue;

        for (const auto& entry : fs::directory_iterator(dir)) {
            if (!entry.is_regular_file()) continue;

            std::string filename = entry.path().filename().string();

            // Check for both "tree-sitter-" and "libtree-sitter-" prefixes
            size_t prefix_len = 0;
            if (filename.find("tree-sitter-") == 0) {
                prefix_len = 12;
            } else if (filename.find("libtree-sitter-") == 0) {
                prefix_len = 15;
            } else {
                continue;
            }

            if (filename.find(".so") == std::string::npos &&
                filename.find(".dylib") == std::string::npos) continue;

            std::string name = filename.substr(prefix_len);
            auto dot_pos = name.find('.');
            if (dot_pos != std::string::npos) {
                name = name.substr(0, dot_pos);
            }

            if (auto lang = load(name, dir)) {
                languages.push_back(*lang);
            }
        }
    }

    return languages;
}

void LanguageLoader::unload(Language& lang) {
    if (lang.handle) {
        dlclose(lang.handle);
        lang.handle = nullptr;
    }
}

}
