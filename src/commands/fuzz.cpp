#include "commands.hpp"
#include "util.hpp"
#include <tree_sitter/api.h>
#include <random>
#include <iostream>

namespace ts::commands {

struct Edit {
    size_t start_byte;
    size_t old_end_byte;
    size_t new_end_byte;
    std::string new_text;
};

Edit generate_random_edit(const std::string& text, std::mt19937& rng) {
    std::uniform_int_distribution<size_t> pos_dist(0, text.length());
    std::uniform_int_distribution<size_t> len_dist(0, std::min<size_t>(20, text.length()));
    std::uniform_int_distribution<int> op_dist(0, 2);

    Edit edit;
    edit.start_byte = pos_dist(rng);

    int op = op_dist(rng);

    if (op == 0) {
        edit.old_end_byte = edit.start_byte;
        size_t insert_len = len_dist(rng) % 10;
        edit.new_text = std::string(insert_len, 'a');
        edit.new_end_byte = edit.start_byte + insert_len;
    } else if (op == 1) {
        size_t delete_len = std::min<size_t>(len_dist(rng), text.length() - edit.start_byte);
        edit.old_end_byte = edit.start_byte + delete_len;
        edit.new_end_byte = edit.start_byte;
    } else {
        size_t replace_len = std::min<size_t>(len_dist(rng), text.length() - edit.start_byte);
        edit.old_end_byte = edit.start_byte + replace_len;
        size_t new_len = len_dist(rng) % 10;
        edit.new_text = std::string(new_len, 'b');
        edit.new_end_byte = edit.start_byte + new_len;
    }

    return edit;
}

std::string apply_edit(const std::string& text, const Edit& edit) {
    return text.substr(0, edit.start_byte) + edit.new_text +
           text.substr(edit.old_end_byte);
}

int Fuzz::execute() {
    // These parameters are accepted for CLI compatibility but not yet implemented
    (void)log;
    (void)log_graph;

    fs::path test_path = path.value_or(fs::current_path());
    fs::path corpus_path = test_path / "test" / "corpus";

    if (subdir.has_value()) {
        corpus_path = corpus_path / *subdir;
    }

    if (!fs::exists(corpus_path)) {
        util::Logger::error("Test corpus not found: " + corpus_path.string());
        return 1;
    }

    auto config = util::Config::load();
    std::string lang_name = test_path.filename().string();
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

    size_t num_edits = edits.value_or(3);
    size_t num_iterations = iterations.value_or(10);
    size_t random_seed = seed.value_or(std::random_device{}());

    std::mt19937 rng(random_seed);

    std::cout << "Fuzzing with seed: " << random_seed << std::endl;
    std::cout << "Edits per iteration: " << num_edits << std::endl;
    std::cout << "Iterations: " << num_iterations << std::endl;

    std::vector<std::string> test_inputs;

    for (const auto& entry : fs::recursive_directory_iterator(corpus_path)) {
        if (entry.is_regular_file() && entry.path().extension() == ".txt") {
            test_inputs.push_back(util::read_file(entry.path()));
        }
    }

    if (test_inputs.empty()) {
        util::Logger::error("No test files found in corpus");
        return 1;
    }

    size_t total_iterations = 0;
    size_t successful_parses = 0;

    for (size_t iter = 0; iter < num_iterations; iter++) {
        for (const auto& input : test_inputs) {
            std::string current_text = input;
            TSTree* tree = ts_parser_parse_string(parser, nullptr,
                                                   current_text.c_str(), current_text.length());

            for (size_t edit_num = 0; edit_num < num_edits; edit_num++) {
                Edit edit = generate_random_edit(current_text, rng);
                current_text = apply_edit(current_text, edit);

                TSTree* new_tree = ts_parser_parse_string(parser, tree,
                                                           current_text.c_str(), current_text.length());

                if (tree) ts_tree_delete(tree);
                tree = new_tree;

                total_iterations++;
                if (tree) {
                    successful_parses++;
                }
            }

            if (tree) ts_tree_delete(tree);
        }

        if ((iter + 1) % 10 == 0 || iter == num_iterations - 1) {
            std::cout << "Progress: " << (iter + 1) << "/" << num_iterations
                     << " (" << successful_parses << "/" << total_iterations << " successful)"
                     << std::endl;
        }
    }

    std::cout << "\nFuzzing complete:" << std::endl;
    std::cout << "  Total parses: " << total_iterations << std::endl;
    std::cout << "  Successful: " << successful_parses << std::endl;
    std::cout << "  Success rate: " << (100.0 * successful_parses / total_iterations) << "%" << std::endl;

    ts_parser_delete(parser);
    util::LanguageLoader::unload(*language);

    return 0;
}

}
