#include "util.hpp"
#include <iostream>
#include <cassert>

void test_basic_run() {
    std::cout << "Testing basic subprocess run..." << std::endl;

    auto result = ts::util::Subprocess::run({"echo", "hello"});
    assert(result.exit_code == 0);
    assert(result.stdout_output.find("hello") != std::string::npos);

    std::cout << "  ✓ Basic run works" << std::endl;
}

void test_exit_code() {
    std::cout << "Testing exit codes..." << std::endl;

    auto result = ts::util::Subprocess::run({"sh", "-c", "exit 42"});
    assert(result.exit_code == 42);

    std::cout << "  ✓ Exit codes captured correctly" << std::endl;
}

void test_stderr() {
    std::cout << "Testing stderr capture..." << std::endl;

    auto result = ts::util::Subprocess::run({"sh", "-c", "echo error >&2"});
    assert(result.exit_code == 0);
    assert(result.stderr_output.find("error") != std::string::npos);

    std::cout << "  ✓ Stderr captured correctly" << std::endl;
}

void test_timeout() {
    std::cout << "Testing timeout..." << std::endl;

    auto result = ts::util::Subprocess::run_with_timeout({"sleep", "10"}, 100000);
    assert(!result.has_value());

    std::cout << "  ✓ Timeout works correctly" << std::endl;
}

void test_quick_completion() {
    std::cout << "Testing quick completion with timeout..." << std::endl;

    auto result = ts::util::Subprocess::run_with_timeout({"echo", "test"}, 1000000);
    assert(result.has_value());
    assert(result->exit_code == 0);

    std::cout << "  ✓ Quick commands complete before timeout" << std::endl;
}

int main() {
    std::cout << "Running subprocess tests...\n" << std::endl;

    try {
        test_basic_run();
        test_exit_code();
        test_stderr();
        test_timeout();
        test_quick_completion();

        std::cout << "\n✓ All subprocess tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n✗ Test failed: " << e.what() << std::endl;
        return 1;
    }
}
