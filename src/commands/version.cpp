#include "commands.hpp"
#include "util.hpp"
#include <nlohmann/json.hpp>
#include <iostream>

using json = nlohmann::json;

namespace ts::commands {

int Version::execute() {
    fs::path package_json = fs::current_path() / "package.json";

    if (!fs::exists(package_json)) {
        util::Logger::error("package.json not found");
        return 1;
    }

    std::string content = util::read_file(package_json);
    json package = json::parse(content);

    if (!package.contains("version")) {
        util::Logger::error("No version field in package.json");
        return 1;
    }

    std::string current_version = package["version"];

    if (!bump) {
        std::cout << current_version << std::endl;
        return 0;
    }

    std::vector<std::string> parts = util::split_string(current_version, '.');
    if (parts.size() != 3) {
        util::Logger::error("Invalid version format: " + current_version);
        return 1;
    }

    int major = std::stoi(parts[0]);
    int minor = std::stoi(parts[1]);
    int patch = std::stoi(parts[2]);

    std::string bump_kind = bump_type.value_or("patch");

    if (bump_kind == "major") {
        major++;
        minor = 0;
        patch = 0;
    } else if (bump_kind == "minor") {
        minor++;
        patch = 0;
    } else if (bump_kind == "patch") {
        patch++;
    } else {
        util::Logger::error("Invalid bump type: " + bump_kind + " (use major/minor/patch)");
        return 1;
    }

    std::string new_version = std::to_string(major) + "." +
                             std::to_string(minor) + "." +
                             std::to_string(patch);

    package["version"] = new_version;

    util::write_file(package_json, package.dump(2));

    std::cout << "Version bumped: " << current_version << " → " << new_version << std::endl;

    return 0;
}

}
