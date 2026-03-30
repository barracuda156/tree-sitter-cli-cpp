#include <CLI/CLI.hpp>
#include "commands.hpp"
#include "util.hpp"
#include <iostream>

#ifndef BUILD_VERSION
#define BUILD_VERSION "0.1.0"
#endif

#ifndef BUILD_SHA
#define BUILD_SHA ""
#endif

int main(int argc, char** argv) {
    CLI::App app{"Tree-sitter parser development tool", "tree-sitter"};
    app.set_version_flag("--version,-v", std::string(BUILD_VERSION) +
                         (std::strlen(BUILD_SHA) > 0 ? " (" BUILD_SHA ")" : ""));
    app.require_subcommand(1);

    bool verbose = false;
    app.add_flag("--verbose", verbose, "Enable verbose logging");

    auto init_config_cmd = app.add_subcommand("init-config", "Generate a default config file");
    ts::commands::InitConfig init_config_opts;

    auto init_cmd = app.add_subcommand("init", "Initialize a grammar repository");
    init_cmd->alias("i");
    ts::commands::Init init_opts;
    init_cmd->add_flag("-u,--update", init_opts.update, "Update outdated files");
    init_cmd->add_option("grammar_path", init_opts.grammar_path, "Grammar directory path");

    auto generate_cmd = app.add_subcommand("generate", "Generate a parser from grammar");
    generate_cmd->alias("gen")->alias("g");
    ts::commands::Generate generate_opts;
    generate_cmd->add_option("grammar_path", generate_opts.grammar_path, "Path to grammar file");
    generate_cmd->add_flag("-l,--log", generate_opts.log, "Show debug log during generation");
    generate_cmd->add_option("--abi", generate_opts.abi_version, "ABI version to generate");
    generate_cmd->add_flag("--no-parser", generate_opts.no_parser, "Only generate grammar.json");
    generate_cmd->add_option("-o,--output", generate_opts.output, "Output directory");
    generate_cmd->add_option("--report-states-for-rule", generate_opts.report_states_for_rule,
                             "Report states for given rule");
    generate_cmd->add_flag("--json-summary", generate_opts.json_summary,
                           "Report conflicts in JSON format");
    generate_cmd->add_option("--js-runtime", generate_opts.js_runtime,
                             "JavaScript runtime for grammar evaluation");

    auto build_cmd = app.add_subcommand("build", "Compile a parser");
    build_cmd->alias("b");
    ts::commands::Build build_opts;
    build_cmd->add_option("path", build_opts.path, "Path to parser directory");
    build_cmd->add_flag("--debug,-0", build_opts.debug, "Build with debug symbols");
    build_cmd->add_option("-o,--output", build_opts.output, "Output directory");
    build_cmd->add_flag("--wasm,-w", build_opts.wasm, "Compile to WebAssembly");
    build_cmd->add_flag("--docker", build_opts.docker, "Run in Docker container");

    auto test_cmd = app.add_subcommand("test", "Run parser tests");
    test_cmd->alias("t");
    ts::commands::Test test_opts;
    test_cmd->add_option("filter", test_opts.filter, "Filter tests by name");
    test_cmd->add_flag("-u,--update", test_opts.update, "Update expected results");
    test_cmd->add_flag("-d,--debug", test_opts.debug, "Enable debug output");
    test_cmd->add_option("--debug-graph", test_opts.debug_graph, "Generate debug graph");
    test_cmd->add_option("--corpus", test_opts.corpus, "Path to test corpus");

    auto parse_cmd = app.add_subcommand("parse", "Parse files");
    parse_cmd->alias("p");
    ts::commands::Parse parse_opts;
    parse_cmd->add_option("paths", parse_opts.paths, "Files to parse")->required();
    parse_cmd->add_option("-s,--scope", parse_opts.scope, "Language scope");
    parse_cmd->add_flag("-d,--debug", parse_opts.debug, "Show debug output");
    parse_cmd->add_option("--debug-graph", parse_opts.debug_graph, "Generate debug graph");
    parse_cmd->add_flag("-q,--quiet", parse_opts.quiet, "Suppress output");
    parse_cmd->add_flag("--stat", parse_opts.stat, "Show statistics");
    parse_cmd->add_option("--timeout", parse_opts.timeout, "Parse timeout in microseconds");
    parse_cmd->add_option("--edits", parse_opts.edits, "Apply edits");
    parse_cmd->add_option("--encoding", parse_opts.encoding, "Input encoding");
    parse_cmd->add_option("--config-path", parse_opts.config_path, "Config file path");

    auto query_cmd = app.add_subcommand("query", "Execute queries on source files");
    query_cmd->alias("q");
    ts::commands::Query query_opts;
    query_cmd->add_option("query_path", query_opts.query_path, "Query file path")->required();
    query_cmd->add_option("paths", query_opts.paths, "Files to query")->required();
    query_cmd->add_option("-s,--scope", query_opts.scope, "Language scope");
    query_cmd->add_flag("--captures", query_opts.captures, "Show capture names");
    query_cmd->add_flag("--test", query_opts.test, "Run query tests");
    query_cmd->add_option("--byte-range", query_opts.byte_range_start, "Byte range start");
    query_cmd->add_option("--byte-range-end", query_opts.byte_range_end, "Byte range end");

    auto highlight_cmd = app.add_subcommand("highlight", "Highlight source files");
    highlight_cmd->alias("hi");
    ts::commands::Highlight highlight_opts;
    highlight_cmd->add_option("paths", highlight_opts.paths, "Files to highlight")->required();
    highlight_cmd->add_option("-s,--scope", highlight_opts.scope, "Language scope");
    highlight_cmd->add_flag("--html", highlight_opts.html, "Output HTML");
    highlight_cmd->add_flag("--check", highlight_opts.check, "Check highlighting");
    highlight_cmd->add_option("--config-path", highlight_opts.config_path, "Config file path");

    auto tags_cmd = app.add_subcommand("tags", "Generate tags from source files");
    ts::commands::Tags tags_opts;
    tags_cmd->add_option("paths", tags_opts.paths, "Files to process")->required();
    tags_cmd->add_option("-s,--scope", tags_opts.scope, "Language scope");
    tags_cmd->add_flag("-q,--quiet", tags_opts.quiet, "Quiet mode");
    tags_cmd->add_option("--config-path", tags_opts.config_path, "Config file path");

    auto fuzz_cmd = app.add_subcommand("fuzz", "Fuzz test a parser");
    fuzz_cmd->alias("f");
    ts::commands::Fuzz fuzz_opts;
    fuzz_cmd->add_option("path", fuzz_opts.path, "Parser path");
    fuzz_cmd->add_option("--edits", fuzz_opts.edits, "Number of edits per iteration");
    fuzz_cmd->add_option("--iterations", fuzz_opts.iterations, "Number of iterations");
    fuzz_cmd->add_option("--seed", fuzz_opts.seed, "Random seed");
    fuzz_cmd->add_flag("--log", fuzz_opts.log, "Enable logging");
    fuzz_cmd->add_flag("--log-graph", fuzz_opts.log_graph, "Enable graph logging");
    fuzz_cmd->add_option("--subdir", fuzz_opts.subdir, "Subdirectory to fuzz");

#ifdef BUILD_PLAYGROUND
    auto playground_cmd = app.add_subcommand("playground", "Start web playground");
    playground_cmd->alias("play")->alias("pg")->alias("web-ui");
    ts::commands::Playground playground_opts;
    playground_cmd->add_option("grammar_path", playground_opts.grammar_path, "Grammar path");
    playground_cmd->add_flag("-q,--quiet", playground_opts.quiet, "Quiet mode");
#endif

    auto version_cmd = app.add_subcommand("version", "Display or bump grammar version");
    ts::commands::Version version_opts;
    version_cmd->add_flag("--bump", version_opts.bump, "Bump version");
    version_cmd->add_option("--type", version_opts.bump_type, "Bump type (major/minor/patch)");

    auto dump_langs_cmd = app.add_subcommand("dump-languages", "List all parsers");
    dump_langs_cmd->alias("langs");
    ts::commands::DumpLanguages dump_langs_opts;

    auto complete_cmd = app.add_subcommand("complete", "Generate shell completions");
    complete_cmd->alias("comp");
    ts::commands::Complete complete_opts;
    complete_cmd->add_option("shell", complete_opts.shell, "Shell type (bash/zsh/fish)")->required();

    CLI11_PARSE(app, argc, argv);

    if (verbose) {
        ts::util::Logger::set_level(ts::util::Logger::Level::Debug);
    }

    if (*init_config_cmd) return init_config_opts.execute();
    if (*init_cmd) return init_opts.execute();
    if (*generate_cmd) return generate_opts.execute();
    if (*build_cmd) return build_opts.execute();
    if (*test_cmd) return test_opts.execute();
    if (*parse_cmd) return parse_opts.execute();
    if (*query_cmd) return query_opts.execute();
    if (*highlight_cmd) return highlight_opts.execute();
    if (*tags_cmd) return tags_opts.execute();
    if (*fuzz_cmd) return fuzz_opts.execute();
#ifdef BUILD_PLAYGROUND
    if (*playground_cmd) return playground_opts.execute();
#endif
    if (*version_cmd) return version_opts.execute();
    if (*dump_langs_cmd) return dump_langs_opts.execute();
    if (*complete_cmd) return complete_opts.execute();

    return 0;
}
