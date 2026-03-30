#include "util.hpp"
#include <iostream>
#include <cassert>
#include <fstream>

void test_read_write_file() {
    std::cout << "Testing file I/O..." << std::endl;

    std::filesystem::path temp_file = "/tmp/tree-sitter-test-file.txt";
    std::string content = "test content\nline 2";

    ts::util::write_file(temp_file, content);
    std::string read_back = ts::util::read_file(temp_file);

    assert(read_back == content);
    std::filesystem::remove(temp_file);

    std::cout << "  ✓ File I/O works" << std::endl;
}

void test_split_string() {
    std::cout << "Testing string split..." << std::endl;

    auto parts = ts::util::split_string("a,b,c", ',');
    assert(parts.size() == 3);
    assert(parts[0] == "a");
    assert(parts[1] == "b");
    assert(parts[2] == "c");

    auto single = ts::util::split_string("hello", ',');
    assert(single.size() == 1);
    assert(single[0] == "hello");

    std::cout << "  ✓ String splitting works" << std::endl;
}

void test_camel_case() {
    std::cout << "Testing camel case conversion..." << std::endl;

    assert(ts::util::to_camel_case("hello-world") == "HelloWorld");
    assert(ts::util::to_camel_case("foo_bar_baz") == "FooBarBaz");
    assert(ts::util::to_camel_case("test") == "Test");

    std::cout << "  ✓ Camel case conversion works" << std::endl;
}

void test_config_load() {
    std::cout << "Testing config loading..." << std::endl;

    auto config = ts::util::Config::load();
    auto dirs = config.get_parser_directories();

    assert(!dirs.empty());

    std::cout << "  ✓ Config loads and has parser directories" << std::endl;
}

int main() {
    std::cout << "Running utility tests...\n" << std::endl;

    try {
        test_read_write_file();
        test_split_string();
        test_camel_case();
        test_config_load();

        std::cout << "\n✓ All utility tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n✗ Test failed: " << e.what() << std::endl;
        return 1;
    }
}
