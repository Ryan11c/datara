cmake_minimum_required(VERSION 3.24)
project(datara VERSION 0.1.0 LANGUAGES CXX)

option(DATARA_BUILD_TESTS "Build the unit tests" ${PROJECT_IS_TOP_LEVEL})
option(DATARA_BUILD_BENCHMARKS "Build the benchmarks" ${PROJECT_IS_TOP_LEVEL})
option(DATARA_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
set(DATARA_SANITIZER "" CACHE STRING "Sanitizers to enable, e.g. 'address,undefined' or 'thread'")

find_package(Threads REQUIRED)
include(cmake/ProjectOptions.cmake)

# Library: all the logic lives here, so the app, tests and benchmarks share it.
add_library(datara
    src/index.cpp
    src/parser.cpp
    src/query.cpp
    src/segment.cpp
    src/storage.cpp
    src/synthetic.cpp
)
target_include_directories(datara PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(datara PUBLIC cxx_std_20)
target_link_libraries(datara PUBLIC Threads::Threads)
datara_set_options(datara)

# Command-line app. The target is datara_cli; the binary is named datara.
add_executable(datara_cli apps/main.cpp)
target_link_libraries(datara_cli PRIVATE datara)
set_target_properties(datara_cli PROPERTIES OUTPUT_NAME datara)
datara_set_options(datara_cli)

if(DATARA_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(DATARA_BUILD_BENCHMARKS)
    add_subdirectory(benchmarks)
endif()
