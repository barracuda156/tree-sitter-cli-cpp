#include "commands.hpp"
#include "util.hpp"
#include <httplib.h>
#include <iostream>
#include <thread>

namespace ts::commands {

int Playground::execute() {
    fs::path grammar_dir = grammar_path.value_or(fs::current_path());

    if (!fs::exists(grammar_dir / "grammar.js")) {
        util::Logger::error("Grammar file not found in: " + grammar_dir.string());
        return 1;
    }

    std::string html_content = R"(<!DOCTYPE html>
<html>
<head>
    <title>Tree-sitter Playground</title>
    <style>
        body { font-family: sans-serif; margin: 20px; }
        textarea { width: 100%; height: 200px; font-family: monospace; }
        pre { background: #f5f5f5; padding: 10px; overflow: auto; }
    </style>
</head>
<body>
    <h1>Tree-sitter Playground</h1>
    <p>This is a minimal playground implementation.</p>
    <p>Full playground functionality requires WebAssembly compilation and browser integration.</p>
    <h2>Input</h2>
    <textarea id="input" placeholder="Enter code to parse..."></textarea>
    <h2>Output</h2>
    <pre id="output">Parse tree will appear here...</pre>
</body>
</html>
)";

    httplib::Server server;

    server.Get("/", [&](const httplib::Request&, httplib::Response& res) {
        res.set_content(html_content, "text/html");
    });

    int port = 8080;
    auto listen_thread = std::thread([&]() {
        server.listen("localhost", port);
    });

    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    if (!quiet) {
        std::cout << "Playground server running at http://localhost:" << port << std::endl;
        std::cout << "Press Ctrl+C to stop" << std::endl;
    }

    listen_thread.join();

    return 0;
}

}
