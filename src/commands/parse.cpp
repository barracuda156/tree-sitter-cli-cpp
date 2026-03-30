#include "commands.hpp"
#include "util.hpp"
#include <tree_sitter/api.h>
#include <iostream>
#include <chrono>

#ifdef HAVE_ICONV
#include <iconv.h>
#include <cerrno>
#include <cstring>
#endif

namespace ts::commands {

#ifdef HAVE_ICONV
static std::string convert_encoding(const std::string& input, const std::string& from_encoding) {
    iconv_t cd = iconv_open("UTF-8", from_encoding.c_str());
    if (cd == (iconv_t)-1) {
        throw std::runtime_error("Unsupported encoding: " + from_encoding);
    }

    size_t inbytesleft = input.size();
    size_t outbytesleft = inbytesleft * 4;
    std::string output(outbytesleft, '\0');

    char* inbuf = const_cast<char*>(input.data());
    char* outbuf = const_cast<char*>(output.data());
    char* outbuf_start = outbuf;

    size_t result = iconv(cd, &inbuf, &inbytesleft, &outbuf, &outbytesleft);

    iconv_close(cd);

    if (result == (size_t)-1) {
        throw std::runtime_error("Encoding conversion failed: " + std::string(strerror(errno)));
    }

    output.resize(outbuf - outbuf_start);
    return output;
}
#endif

void print_tree(TSNode node, const std::string& source, int depth = 0) {
    std::string indent(depth * 2, ' ');

    const char* type = ts_node_type(node);
    TSPoint start = ts_node_start_point(node);
    TSPoint end = ts_node_end_point(node);

    std::cout << indent << "(" << type;

    if (ts_node_child_count(node) == 0) {
        uint32_t start_byte = ts_node_start_byte(node);
        uint32_t end_byte = ts_node_end_byte(node);
        std::string text = source.substr(start_byte, end_byte - start_byte);

        if (text.length() <= 20) {
            std::cout << " \"" << text << "\"";
        }
    }

    std::cout << " [" << start.row << ":" << start.column << " - "
              << end.row << ":" << end.column << "]";

    uint32_t child_count = ts_node_child_count(node);
    if (child_count > 0) {
        std::cout << std::endl;
        for (uint32_t i = 0; i < child_count; i++) {
            print_tree(ts_node_child(node, i), source, depth + 1);
        }
        std::cout << indent;
    }

    std::cout << ")" << std::endl;
}

int Parse::execute() {
    auto config_obj = util::Config::load();

    // These parameters are accepted for CLI compatibility but not yet implemented
    (void)timeout;
    (void)edits;
    (void)debug_graph;
    (void)config_path;

#ifndef HAVE_ICONV
    if (encoding != "utf8" && encoding != "utf-8") {
        util::Logger::error("Encoding support not available (iconv not found during build)");
        return 1;
    }
#endif

    std::string lang_name;
    if (scope.has_value()) {
        lang_name = *scope;
        if (lang_name.find("source.") == 0) {
            lang_name = lang_name.substr(7);
        }
    } else {
        if (!paths.empty()) {
            std::string ext = paths[0].extension().string();
            if (!ext.empty() && ext[0] == '.') {
                lang_name = ext.substr(1);
            }
        }
    }

    if (lang_name.empty()) {
        util::Logger::error("Cannot determine language. Use --scope to specify.");
        return 1;
    }

    auto language = util::LanguageLoader::load_from_config(lang_name, config_obj);
    if (!language) {
        util::Logger::error("Failed to load language: " + lang_name);
        return 1;
    }

    TSParser* parser = ts_parser_new();
    ts_parser_set_language(parser, language->language);

    size_t total_bytes = 0;
    size_t successful_parses = 0;
    auto start_time = std::chrono::high_resolution_clock::now();

    for (const auto& path : paths) {
        if (!fs::exists(path)) {
            util::Logger::error("File not found: " + path.string());
            continue;
        }

        std::string content = util::read_file(path);

#ifdef HAVE_ICONV
        if (encoding != "utf8" && encoding != "utf-8") {
            try {
                content = convert_encoding(content, encoding);
            } catch (const std::exception& e) {
                util::Logger::error("Failed to convert encoding for " + path.string() + ": " + e.what());
                continue;
            }
        }
#endif

        total_bytes += content.length();

        TSTree* tree = ts_parser_parse_string(parser, nullptr, content.c_str(), content.length());

        if (tree) {
            TSNode root = ts_tree_root_node(tree);
            successful_parses++;

            if (!quiet) {
                std::cout << "File: " << path << std::endl;
                if (debug) {
                    print_tree(root, content);
                } else {
                    std::cout << "(parsed successfully)" << std::endl;
                }
                std::cout << std::endl;
            }

            ts_tree_delete(tree);
        } else {
            util::Logger::error("Failed to parse: " + path.string());
        }
    }

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time);

    if (stat) {
        std::cout << "\nStatistics:" << std::endl;
        std::cout << "  Files parsed: " << successful_parses << "/" << paths.size() << std::endl;
        std::cout << "  Total bytes: " << total_bytes << std::endl;
        std::cout << "  Duration: " << duration.count() << "ms" << std::endl;
        if (duration.count() > 0) {
            std::cout << "  Speed: " << (total_bytes / duration.count()) << " bytes/ms" << std::endl;
        }
    }

    ts_parser_delete(parser);
    util::LanguageLoader::unload(*language);

    return successful_parses == paths.size() ? 0 : 1;
}

}
