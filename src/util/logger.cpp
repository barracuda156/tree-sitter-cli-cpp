#include "util.hpp"
#include <iostream>

namespace ts::util {

Logger::Level Logger::current_level = Logger::Level::Info;

void Logger::set_level(Level level) {
    current_level = level;
}

void Logger::debug(const std::string& msg) {
    if (current_level <= Level::Debug) {
        std::cerr << "[DEBUG] " << msg << std::endl;
    }
}

void Logger::info(const std::string& msg) {
    if (current_level <= Level::Info) {
        std::cout << msg << std::endl;
    }
}

void Logger::warn(const std::string& msg) {
    if (current_level <= Level::Warn) {
        std::cerr << "[WARN] " << msg << std::endl;
    }
}

void Logger::error(const std::string& msg) {
    if (current_level <= Level::Error) {
        std::cerr << "[ERROR] " << msg << std::endl;
    }
}

}
