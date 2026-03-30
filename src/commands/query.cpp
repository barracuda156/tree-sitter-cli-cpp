#include "commands.hpp"
#include "util.hpp"
#include <tree_sitter/api.h>
#include <iostream>

namespace ts::commands {

int Query::execute() {
    // These parameters are accepted for CLI compatibility but not yet implemented
    (void)test;
    (void)row_range_start;
    (void)row_range_end;

    if (!fs::exists(query_path)) {
        util::Logger::error("Query file not found: " + query_path.string());
        return 1;
    }

    std::string query_source = util::read_file(query_path);

    auto config = util::Config::load();
    std::string lang_name;

    if (scope.has_value()) {
        lang_name = *scope;
        if (lang_name.find("source.") == 0) {
            lang_name = lang_name.substr(7);
        }
    } else if (!paths.empty()) {
        std::string ext = paths[0].extension().string();
        if (!ext.empty() && ext[0] == '.') {
            lang_name = ext.substr(1);
        }
    }

    if (lang_name.empty()) {
        util::Logger::error("Cannot determine language. Use --scope to specify.");
        return 1;
    }

    auto language = util::LanguageLoader::load_from_config(lang_name, config);
    if (!language) {
        util::Logger::error("Failed to load language: " + lang_name);
        return 1;
    }

    uint32_t error_offset;
    TSQueryError error_type;
    TSQuery* query = ts_query_new(language->language, query_source.c_str(),
                                   query_source.length(), &error_offset, &error_type);

    if (!query) {
        util::Logger::error("Query parsing failed at offset " + std::to_string(error_offset));
        util::LanguageLoader::unload(*language);
        return 1;
    }

    TSParser* parser = ts_parser_new();
    ts_parser_set_language(parser, language->language);

    for (const auto& path : paths) {
        if (!fs::exists(path)) {
            util::Logger::error("File not found: " + path.string());
            continue;
        }

        std::string content = util::read_file(path);
        TSTree* tree = ts_parser_parse_string(parser, nullptr, content.c_str(), content.length());

        if (!tree) {
            util::Logger::error("Failed to parse: " + path.string());
            continue;
        }

        TSNode root = ts_tree_root_node(tree);
        TSQueryCursor* cursor = ts_query_cursor_new();

        if (byte_range_start.has_value() && byte_range_end.has_value()) {
            ts_query_cursor_set_byte_range(cursor, *byte_range_start, *byte_range_end);
        }

        ts_query_cursor_exec(cursor, query, root);

        TSQueryMatch match;
        while (ts_query_cursor_next_match(cursor, &match)) {
            std::cout << path.string() << ":";

            for (uint16_t i = 0; i < match.capture_count; i++) {
                TSQueryCapture capture = match.captures[i];
                TSNode node = capture.node;

                TSPoint start = ts_node_start_point(node);
                TSPoint end = ts_node_end_point(node);

                std::cout << " [" << start.row << ":" << start.column << "-"
                         << end.row << ":" << end.column << "]";

                if (captures) {
                    uint32_t length;
                    const char* name = ts_query_capture_name_for_id(query, capture.index, &length);
                    std::cout << " @" << std::string(name, length);
                }

                uint32_t start_byte = ts_node_start_byte(node);
                uint32_t end_byte = ts_node_end_byte(node);
                std::string text = content.substr(start_byte, end_byte - start_byte);

                if (text.length() <= 50) {
                    std::cout << " \"" << text << "\"";
                }
            }

            std::cout << std::endl;
        }

        ts_query_cursor_delete(cursor);
        ts_tree_delete(tree);
    }

    ts_query_delete(query);
    ts_parser_delete(parser);
    util::LanguageLoader::unload(*language);

    return 0;
}

}
