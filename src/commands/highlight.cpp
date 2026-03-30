#include "commands.hpp"
#include "util.hpp"
#include <tree_sitter/api.h>
#include <iostream>
#include <map>
#include <vector>
#include <algorithm>
#include <cstddef>

namespace ts::commands {

struct HighlightRange {
    size_t start_byte;
    size_t end_byte;
    std::string capture_name;
};

static const std::map<std::string, std::string> ANSI_COLORS = {
    {"keyword", "\033[35m"},           // Magenta
    {"keyword.directive", "\033[95m"}, // Bright magenta
    {"function", "\033[34m"},          // Blue
    {"function.call", "\033[34m"},     // Blue
    {"method", "\033[34m"},            // Blue
    {"method.call", "\033[34m"},       // Blue
    {"type", "\033[36m"},              // Cyan
    {"type.builtin", "\033[36m"},      // Cyan
    {"string", "\033[32m"},            // Green
    {"number", "\033[33m"},            // Yellow
    {"constant", "\033[33m"},          // Yellow
    {"constant.builtin", "\033[33m"},  // Yellow
    {"comment", "\033[90m"},           // Gray
    {"operator", "\033[37m"},          // White
    {"variable", "\033[37m"},          // White
    {"variable.builtin", "\033[96m"},  // Bright cyan
    {"property", "\033[36m"},          // Cyan
    {"parameter", "\033[37m"},         // White
    {"punctuation", "\033[37m"},       // White
    {"punctuation.delimiter", "\033[37m"}, // White
    {"punctuation.bracket", "\033[37m"}, // White
};

static const char* ANSI_RESET = "\033[0m";
static const char* ANSI_BOLD = "\033[1m";
static const char* ANSI_ITALIC = "\033[3m";
static const char* ANSI_UNDERLINE = "\033[4m";

static std::string get_ansi_color(const std::string& capture, const util::Config& config) {
    // First check user config theme
    auto theme_it = config.theme.find(capture);
    if (theme_it != config.theme.end()) {
        const auto& style = theme_it->second;
        std::string result = style.color;
        if (style.bold) result += ANSI_BOLD;
        if (style.italic) result += ANSI_ITALIC;
        if (style.underline) result += ANSI_UNDERLINE;
        return result;
    }

    // Try base capture name (e.g., "keyword" from "keyword.directive")
    size_t dot_pos = capture.find('.');
    if (dot_pos != std::string::npos) {
        std::string base = capture.substr(0, dot_pos);
        theme_it = config.theme.find(base);
        if (theme_it != config.theme.end()) {
            const auto& style = theme_it->second;
            std::string result = style.color;
            if (style.bold) result += ANSI_BOLD;
            if (style.italic) result += ANSI_ITALIC;
            if (style.underline) result += ANSI_UNDERLINE;
            return result;
        }
    }

    // Fall back to built-in colors
    auto it = ANSI_COLORS.find(capture);
    if (it != ANSI_COLORS.end()) {
        return it->second;
    }

    if (dot_pos != std::string::npos) {
        std::string base = capture.substr(0, dot_pos);
        it = ANSI_COLORS.find(base);
        if (it != ANSI_COLORS.end()) {
            return it->second;
        }
    }

    return "";
}

static std::string highlight_ansi(const std::string& source, const std::vector<HighlightRange>& highlights, const util::Config& config) {
    std::string result;
    size_t pos = 0;

    for (const auto& hl : highlights) {
        // Skip highlights that overlap with already-output text
        if (hl.end_byte <= pos) {
            continue;
        }

        // If this highlight starts before current position, adjust start
        size_t actual_start = std::max(hl.start_byte, pos);

        // Output unhighlighted text before this highlight
        if (actual_start > pos) {
            result += source.substr(pos, actual_start - pos);
        }

        std::string color = get_ansi_color(hl.capture_name, config);
        if (!color.empty()) {
            result += color;
        }

        result += source.substr(actual_start, hl.end_byte - actual_start);

        if (!color.empty()) {
            result += ANSI_RESET;
        }

        pos = hl.end_byte;
    }

    if (pos < source.length()) {
        result += source.substr(pos);
    }

    return result;
}

static std::string highlight_html(const std::string& source, const std::vector<HighlightRange>& highlights) {
    std::string result = "<pre><code>";
    size_t pos = 0;

    auto html_escape = [](const std::string& s) {
        std::string escaped;
        for (char c : s) {
            switch (c) {
                case '&': escaped += "&amp;"; break;
                case '<': escaped += "&lt;"; break;
                case '>': escaped += "&gt;"; break;
                case '"': escaped += "&quot;"; break;
                default: escaped += c;
            }
        }
        return escaped;
    };

    for (const auto& hl : highlights) {
        // Skip highlights that overlap with already-output text
        if (hl.end_byte <= pos) {
            continue;
        }

        // If this highlight starts before current position, adjust start
        size_t actual_start = std::max(hl.start_byte, pos);

        // Output unhighlighted text before this highlight
        if (actual_start > pos) {
            result += html_escape(source.substr(pos, actual_start - pos));
        }

        result += "<span class=\"" + hl.capture_name + "\">";
        result += html_escape(source.substr(actual_start, hl.end_byte - actual_start));
        result += "</span>";

        pos = hl.end_byte;
    }

    if (pos < source.length()) {
        result += html_escape(source.substr(pos));
    }

    result += "</code></pre>";
    return result;
}

int Highlight::execute() {
    (void)check;
    (void)config_path;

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

    fs::path query_path = fs::current_path() / "queries" / "highlights.scm";
    if (!fs::exists(query_path)) {
        util::Logger::warn("Highlight query not found: " + query_path.string());
        util::Logger::info("Outputting without syntax highlighting");

        for (const auto& path : paths) {
            if (!fs::exists(path)) {
                util::Logger::error("File not found: " + path.string());
                continue;
            }
            std::string content = util::read_file(path);
            std::cout << content << std::endl;
        }

        util::LanguageLoader::unload(*language);
        return 0;
    }

    std::string query_source = util::read_file(query_path);
    uint32_t error_offset;
    TSQueryError error_type;
    TSQuery* query = ts_query_new(language->language, query_source.c_str(),
                                   query_source.length(), &error_offset, &error_type);

    if (!query) {
        util::Logger::error("Failed to parse highlight query at offset " + std::to_string(error_offset));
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
        ts_query_cursor_exec(cursor, query, root);

        std::vector<HighlightRange> highlights;
        TSQueryMatch match;

        while (ts_query_cursor_next_match(cursor, &match)) {
            for (uint16_t i = 0; i < match.capture_count; i++) {
                TSQueryCapture capture = match.captures[i];
                TSNode node = capture.node;

                uint32_t length;
                const char* name = ts_query_capture_name_for_id(query, capture.index, &length);

                HighlightRange hl;
                hl.start_byte = ts_node_start_byte(node);
                hl.end_byte = ts_node_end_byte(node);
                hl.capture_name = std::string(name, length);
                highlights.push_back(hl);
            }
        }

        std::sort(highlights.begin(), highlights.end(),
                  [](const HighlightRange& a, const HighlightRange& b) {
                      return a.start_byte < b.start_byte;
                  });

        if (html) {
            std::cout << highlight_html(content, highlights) << std::endl;
        } else {
            std::cout << highlight_ansi(content, highlights, config) << std::endl;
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
