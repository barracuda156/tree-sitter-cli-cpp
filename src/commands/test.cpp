#include "commands.hpp"
#include "util.hpp"
#include <tree_sitter/api.h>
#include <iostream>
#include <regex>

namespace ts::commands {

struct TestCase {
    std::string name;
    std::string input;
    std::string expected_output;
    size_t line_number;
};

std::vector<TestCase> parse_corpus_file(const fs::path& path) {
    std::vector<TestCase> tests;
    std::string content = util::read_file(path);

    std::regex separator_regex(R"(^={3,}$)", std::regex::multiline);
    std::regex divider_regex(R"(^-{3,}$)", std::regex::multiline);

    auto lines = util::split_string(content, '\n');
    size_t i = 0;

    while (i < lines.size()) {
        if (std::regex_match(lines[i], separator_regex)) {
            if (i + 1 < lines.size()) {
                TestCase test;
                test.line_number = i + 1;
                test.name = lines[i + 1];
                i += 2;

                if (i < lines.size() && std::regex_match(lines[i], separator_regex)) {
                    i++;
                }

                std::string input_section;
                while (i < lines.size() && !std::regex_match(lines[i], divider_regex)) {
                    input_section += lines[i] + "\n";
                    i++;
                }

                test.input = input_section;

                if (i < lines.size() && std::regex_match(lines[i], divider_regex)) {
                    i++;
                }

                std::string output_section;
                while (i < lines.size() && !std::regex_match(lines[i], separator_regex)) {
                    output_section += lines[i] + "\n";
                    i++;
                }

                test.expected_output = output_section;
                tests.push_back(test);
            }
        } else {
            i++;
        }
    }

    return tests;
}

std::string tree_to_string(TSNode node, const std::string& source) {
    std::string result = "(";
    result += ts_node_type(node);

    uint32_t child_count = ts_node_child_count(node);
    for (uint32_t i = 0; i < child_count; i++) {
        TSNode child = ts_node_child(node, i);
        result += " ";
        if (ts_node_child_count(child) == 0) {
            uint32_t start = ts_node_start_byte(child);
            uint32_t end = ts_node_end_byte(child);
            result += source.substr(start, end - start);
        } else {
            result += tree_to_string(child, source);
        }
    }

    result += ")";
    return result;
}

int Test::execute() {
    // These parameters are accepted for CLI compatibility but not yet implemented
    (void)update;
    (void)debug_graph;

    fs::path corpus_path = corpus.value_or(fs::current_path() / "test" / "corpus");

    if (!fs::exists(corpus_path)) {
        util::Logger::error("Test corpus not found: " + corpus_path.string());
        return 1;
    }

    auto config = util::Config::load();
    std::string lang_name = fs::current_path().filename().string();
    if (lang_name.find("tree-sitter-") == 0) {
        lang_name = lang_name.substr(12);
    }

    auto language = util::LanguageLoader::load_from_config(lang_name, config);
    if (!language) {
        util::Logger::error("Failed to load language: " + lang_name);
        return 1;
    }

    TSParser* parser = ts_parser_new();
    ts_parser_set_language(parser, language->language);

    int total_tests = 0;
    int passed_tests = 0;
    int failed_tests = 0;

    for (const auto& entry : fs::recursive_directory_iterator(corpus_path)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".txt") {
            continue;
        }

        auto tests = parse_corpus_file(entry.path());

        for (const auto& test : tests) {
            if (!filter.empty()) {
                bool matches = false;
                for (const auto& f : filter) {
                    if (test.name.find(f) != std::string::npos) {
                        matches = true;
                        break;
                    }
                }
                if (!matches) continue;
            }

            total_tests++;

            TSTree* tree = ts_parser_parse_string(parser, nullptr, test.input.c_str(), test.input.length());
            TSNode root = ts_tree_root_node(tree);

            std::string actual_output = tree_to_string(root, test.input);

            std::string expected = test.expected_output;
            expected.erase(0, expected.find_first_not_of(" \n\r\t"));
            expected.erase(expected.find_last_not_of(" \n\r\t") + 1);

            actual_output.erase(0, actual_output.find_first_not_of(" \n\r\t"));
            actual_output.erase(actual_output.find_last_not_of(" \n\r\t") + 1);

            if (actual_output == expected) {
                passed_tests++;
                if (!debug) {
                    std::cout << "." << std::flush;
                } else {
                    std::cout << "✓ " << test.name << std::endl;
                }
            } else {
                failed_tests++;
                std::cout << "\n✗ " << test.name << " (" << entry.path().filename().string()
                         << ":" << test.line_number << ")" << std::endl;

                if (debug) {
                    std::cout << "Expected:\n" << expected << std::endl;
                    std::cout << "Actual:\n" << actual_output << std::endl;
                }
            }

            ts_tree_delete(tree);
        }
    }

    std::cout << "\n\n" << passed_tests << " passed, " << failed_tests << " failed, "
              << total_tests << " total" << std::endl;

    ts_parser_delete(parser);
    util::LanguageLoader::unload(*language);

    return failed_tests > 0 ? 1 : 0;
}

}
