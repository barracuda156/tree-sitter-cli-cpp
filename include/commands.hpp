#pragma once

#include <string>
#include <vector>
#include <filesystem>
#include <optional>

namespace fs = std::filesystem;

namespace ts::commands {

struct InitConfig {
    int execute();
};

struct Init {
    bool update = false;
    std::optional<fs::path> grammar_path;
    int execute();
};

struct Generate {
    std::optional<fs::path> grammar_path;
    bool log = false;
    std::optional<std::string> abi_version;
    bool no_parser = false;
    std::optional<fs::path> output;
    std::optional<std::string> report_states_for_rule;
    bool json_summary = false;
    std::optional<std::string> js_runtime;
    int execute();
};

struct Build {
    std::optional<fs::path> path;
    bool debug = false;
    std::optional<fs::path> output;
    bool wasm = false;
    bool docker = false;
    int execute();
};

struct Test {
    std::vector<std::string> filter;
    bool update = false;
    bool debug = false;
    std::optional<std::string> debug_graph;
    std::optional<fs::path> corpus;
    int execute();
};

struct Parse {
    std::vector<fs::path> paths;
    std::optional<std::string> scope;
    bool debug = false;
    std::optional<std::string> debug_graph;
    bool quiet = false;
    bool stat = false;
    std::optional<size_t> timeout;
    std::vector<std::string> edits;
    std::string encoding = "utf8";
    std::optional<fs::path> config_path;
    int execute();
};

struct Query {
    fs::path query_path;
    std::vector<fs::path> paths;
    std::optional<std::string> scope;
    bool captures = false;
    bool test = false;
    std::optional<size_t> byte_range_start;
    std::optional<size_t> byte_range_end;
    std::optional<size_t> row_range_start;
    std::optional<size_t> row_range_end;
    int execute();
};

struct Highlight {
    std::vector<fs::path> paths;
    std::optional<std::string> scope;
    bool html = false;
    bool check = false;
    std::optional<fs::path> config_path;
    int execute();
};

struct Tags {
    std::vector<fs::path> paths;
    std::optional<std::string> scope;
    bool quiet = false;
    std::optional<fs::path> config_path;
    int execute();
};

struct Fuzz {
    std::optional<fs::path> path;
    std::optional<size_t> edits;
    std::optional<size_t> iterations;
    std::optional<size_t> seed;
    bool log = false;
    bool log_graph = false;
    std::optional<std::string> subdir;
    int execute();
};

struct Playground {
    std::optional<fs::path> grammar_path;
    bool quiet = false;
    int execute();
};

struct Version {
    bool bump;
    std::optional<std::string> bump_type;
    int execute();
};

struct DumpLanguages {
    int execute();
};

struct Complete {
    std::string shell;
    int execute();
};

}
