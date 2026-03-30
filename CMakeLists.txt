cmake_minimum_required(VERSION 3.20)
project(tree-sitter-cli-cpp VERSION 0.1.1 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(USE_SYSTEM_TREE_SITTER "Use system-installed tree-sitter library" ON)
option(USE_SYSTEM_CLI11 "Use system-installed CLI11" OFF)
option(USE_SYSTEM_JSON "Use system-installed nlohmann_json" OFF)
option(USE_SYSTEM_HTTPLIB "Use system-installed cpp-httplib" OFF)
option(BUILD_WASM_SUPPORT "Build with WebAssembly support" OFF)
option(BUILD_PLAYGROUND "Build playground command (requires cpp-httplib)" OFF)
option(BUILD_TESTS "Build test executables" ON)
set(ICONV_PREFIX "" CACHE PATH "Path to iconv installation (if not in standard location)")
set(TREE_SITTER_LIBDIR "" CACHE PATH "Additional directory to search for tree-sitter language parsers")

find_package(Threads REQUIRED)

# Find iconv
if(ICONV_PREFIX)
    set(CMAKE_PREFIX_PATH "${ICONV_PREFIX};${CMAKE_PREFIX_PATH}")
    find_path(ICONV_INCLUDE_DIR iconv.h PATHS ${ICONV_PREFIX}/include NO_DEFAULT_PATH)
    find_library(ICONV_LIBRARY NAMES iconv libiconv PATHS ${ICONV_PREFIX}/lib NO_DEFAULT_PATH)
else()
    find_path(ICONV_INCLUDE_DIR iconv.h)
    find_library(ICONV_LIBRARY NAMES iconv libiconv)
endif()

if(ICONV_INCLUDE_DIR)
    message(STATUS "Found iconv: ${ICONV_INCLUDE_DIR}")
    set(HAVE_ICONV ON)
    if(ICONV_LIBRARY)
        message(STATUS "iconv library: ${ICONV_LIBRARY}")
    else()
        message(STATUS "iconv library: built-in to libc")
    endif()
else()
    message(WARNING "iconv not found - encoding support will be disabled")
    set(HAVE_ICONV OFF)
endif()

if(USE_SYSTEM_TREE_SITTER)
    find_library(TREE_SITTER_LIB tree-sitter)
    find_path(TREE_SITTER_INCLUDE tree_sitter/api.h)

    if(NOT TREE_SITTER_LIB OR NOT TREE_SITTER_INCLUDE)
        message(FATAL_ERROR "tree-sitter library not found. Install it or set USE_SYSTEM_TREE_SITTER=OFF")
    endif()

    add_library(libtreesitter INTERFACE)
    target_include_directories(libtreesitter INTERFACE ${TREE_SITTER_INCLUDE})
    target_link_libraries(libtreesitter INTERFACE ${TREE_SITTER_LIB})
else()
    message(FATAL_ERROR "Building tree-sitter from source not yet implemented")
endif()

include(FetchContent)

set(FETCHCONTENT_QUIET OFF)

if(USE_SYSTEM_CLI11)
    message(STATUS "Using system CLI11")
    find_package(CLI11 2.0 REQUIRED)
else()
    message(STATUS "Fetching CLI11 from GitHub...")
    FetchContent_Declare(
        cli11
        GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
        GIT_TAG v2.4.1
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
    )
    FetchContent_MakeAvailable(cli11)
    message(STATUS "CLI11 fetched successfully")
endif()

if(USE_SYSTEM_JSON)
    message(STATUS "Using system nlohmann_json")
    find_package(nlohmann_json 3.0 REQUIRED)
else()
    message(STATUS "Fetching nlohmann/json from GitHub...")
    FetchContent_Declare(
        json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG v3.11.3
        GIT_SHALLOW TRUE
        GIT_PROGRESS TRUE
    )
    FetchContent_MakeAvailable(json)
    message(STATUS "nlohmann/json fetched successfully")
endif()

if(BUILD_PLAYGROUND)
    if(USE_SYSTEM_HTTPLIB)
        message(STATUS "Using system cpp-httplib")
        find_package(httplib REQUIRED)
    else()
        message(STATUS "Fetching cpp-httplib from GitHub...")

        # Disable optional features we don't need (no HTTPS, compression for simple playground)
        set(HTTPLIB_REQUIRE_OPENSSL OFF CACHE BOOL "" FORCE)
        set(HTTPLIB_REQUIRE_ZLIB OFF CACHE BOOL "" FORCE)
        set(HTTPLIB_REQUIRE_ZSTD OFF CACHE BOOL "" FORCE)

        FetchContent_Declare(
            httplib
            GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
            GIT_TAG v0.15.3
            GIT_SHALLOW TRUE
            GIT_PROGRESS TRUE
        )
        FetchContent_MakeAvailable(httplib)
        message(STATUS "cpp-httplib fetched successfully")
    endif()
else()
    message(STATUS "Playground disabled (enable with -DBUILD_PLAYGROUND=ON)")
endif()

set(TREE_SITTER_SOURCES
    src/main.cpp
    src/commands/init.cpp
    src/commands/generate.cpp
    src/commands/build.cpp
    src/commands/test.cpp
    src/commands/parse.cpp
    src/commands/query.cpp
    src/commands/highlight.cpp
    src/commands/tags.cpp
    src/commands/fuzz.cpp
    src/commands/version.cpp
    src/commands/complete.cpp
    src/util/loader.cpp
    src/util/config.cpp
    src/util/logger.cpp
    src/util/subprocess.cpp
    src/util/template_files.cpp
)

if(BUILD_PLAYGROUND)
    list(APPEND TREE_SITTER_SOURCES src/commands/playground.cpp)
endif()

add_executable(tree-sitter-cli ${TREE_SITTER_SOURCES})

target_include_directories(tree-sitter-cli PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(tree-sitter-cli PRIVATE
    libtreesitter
    CLI11::CLI11
    nlohmann_json::nlohmann_json
    Threads::Threads
    ${CMAKE_DL_LIBS}
)

if(BUILD_PLAYGROUND)
    target_link_libraries(tree-sitter-cli PRIVATE httplib::httplib)
    target_compile_definitions(tree-sitter-cli PRIVATE BUILD_PLAYGROUND)
endif()

if(HAVE_ICONV)
    target_compile_definitions(tree-sitter-cli PRIVATE HAVE_ICONV)
    if(ICONV_INCLUDE_DIR)
        target_include_directories(tree-sitter-cli PRIVATE ${ICONV_INCLUDE_DIR})
    endif()
    if(ICONV_LIBRARY)
        target_link_libraries(tree-sitter-cli PRIVATE ${ICONV_LIBRARY})
    endif()
endif()

if(TREE_SITTER_LIBDIR)
    message(STATUS "Additional parser search directory: ${TREE_SITTER_LIBDIR}")
    target_compile_definitions(tree-sitter-cli PRIVATE DEFAULT_PARSER_DIR="${TREE_SITTER_LIBDIR}")
endif()

target_compile_options(tree-sitter-cli PRIVATE
    -Wall -Wextra -Wpedantic
    $<$<CONFIG:Release>:-O3>
    $<$<CONFIG:Debug>:-g -O0>
)

set_target_properties(tree-sitter-cli PROPERTIES
    OUTPUT_NAME "tree-sitter"
)

install(TARGETS tree-sitter-cli
    RUNTIME DESTINATION bin
)

execute_process(
    COMMAND git rev-parse --short HEAD
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    OUTPUT_VARIABLE GIT_SHA
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)

if(GIT_SHA)
    target_compile_definitions(tree-sitter-cli PRIVATE BUILD_SHA="${GIT_SHA}")
endif()

if(BUILD_TESTS)
    enable_testing()

    add_executable(test_subprocess
        test/test_subprocess.cpp
        src/util/subprocess.cpp
        src/util/logger.cpp
    )

    target_include_directories(test_subprocess PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    target_link_libraries(test_subprocess PRIVATE
        libtreesitter
        Threads::Threads
    )

    add_executable(test_utils
        test/test_utils.cpp
        src/util/template_files.cpp
        src/util/subprocess.cpp
        src/util/config.cpp
        src/util/logger.cpp
    )

    target_include_directories(test_utils PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    target_link_libraries(test_utils PRIVATE
        libtreesitter
        nlohmann_json::nlohmann_json
    )

    add_test(NAME subprocess_tests COMMAND test_subprocess)
    add_test(NAME utils_tests COMMAND test_utils)
    add_test(NAME integration_tests
        COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/test/integration_test.sh ${CMAKE_CURRENT_BINARY_DIR}/tree-sitter
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )

    message(STATUS "Tests enabled (disable with -DBUILD_TESTS=OFF)")
else()
    message(STATUS "Tests disabled")
endif()
