#pragma once

#include <string>
#include <vector>
#include <map>
#include <filesystem>
#include <optional>
#include <tree_sitter/api.h>

namespace fs = std::filesystem;

namespace ts::util {

class Logger {
public:
    enum class Level { Debug, Info, Warn, Error };

    static void set_level(Level level);
    static void debug(const std::string& msg);
    static void info(const std::string& msg);
    static void warn(const std::string& msg);
    static void error(const std::string& msg);

private:
    static Level current_level;
};

struct HighlightStyle {
    std::string color;
    bool bold = false;
    bool italic = false;
    bool underline = false;
};

struct Config {
    fs::path config_dir;
    std::map<std::string, HighlightStyle> theme;

    static Config load();
    std::vector<fs::path> get_parser_directories() const;
    void save() const;
};

class LanguageLoader {
public:
    struct Language {
        void* handle;
        const TSLanguage* language;
        std::string name;
        fs::path path;
    };

    static std::optional<Language> load(const std::string& name, const fs::path& path = {});
    static std::optional<Language> load_from_config(const std::string& name, const Config& config);
    static std::vector<Language> load_all(const Config& config);
    static void unload(Language& lang);
};

class Subprocess {
public:
    struct Result {
        int exit_code;
        std::string stdout_output;
        std::string stderr_output;
    };

    static Result run(const std::vector<std::string>& args,
                     const fs::path& cwd = {},
                     const std::vector<std::pair<std::string, std::string>>& env = {});

    static std::optional<Result> run_with_timeout(const std::vector<std::string>& args,
                                                   size_t timeout_us,
                                                   const fs::path& cwd = {});
};

class TemplateFiles {
public:
    static bool initialize_grammar(const fs::path& path, const std::string& name);
    static std::string get_default_config();
};

std::string read_file(const fs::path& path);
void write_file(const fs::path& path, const std::string& content);
bool compile_parser(const fs::path& src_dir, const fs::path& output_path, bool debug = false);
std::string get_node_executable();
std::vector<std::string> split_string(const std::string& str, char delim);

}


