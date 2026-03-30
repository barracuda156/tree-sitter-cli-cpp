#include "commands.hpp"
#include "util.hpp"
#include <iostream>

namespace ts::commands {

int Tags::execute() {
    // These parameters are accepted for CLI compatibility but not yet implemented
    (void)scope;
    (void)config_path;

    util::Logger::error("Tags command requires tree-sitter-tags library");
    util::Logger::info("This is a minimal implementation - full tagging not yet supported");

    for (const auto& path : paths) {
        if (!fs::exists(path)) {
            util::Logger::error("File not found: " + path.string());
            continue;
        }

        if (!quiet) {
            std::cout << "File: " << path << std::endl;
        }
    }

    return 0;
}

}
