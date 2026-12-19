cmake_minimum_required(VERSION 3.14)
project(vehicle_diagnostic_log_analyzer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SQLite3 REQUIRED)

add_library(diagcore
    src/Event.cpp
    src/Parser.cpp
    src/Database.cpp
    src/Analyzer.cpp)
target_include_directories(diagcore PUBLIC include)
target_link_libraries(diagcore PUBLIC SQLite::SQLite3)
target_compile_options(diagcore PRIVATE -Wall -Wextra -Wpedantic)

add_executable(diagtool src/main.cpp)
target_link_libraries(diagtool PRIVATE diagcore)
target_compile_options(diagtool PRIVATE -Wall -Wextra -Wpedantic)

add_executable(gen_log tools/gen_log.cpp)

enable_testing()
add_executable(run_tests tests/test_main.cpp)
target_link_libraries(run_tests PRIVATE diagcore)
add_test(NAME unit_tests COMMAND run_tests)
