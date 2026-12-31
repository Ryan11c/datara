include(FetchContent)
FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.17.0
    GIT_SHALLOW TRUE
)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)
include(GoogleTest)

add_executable(datara_tests
    can_source_test.cpp
    parser_test.cpp
    query_test.cpp
    segment_test.cpp
    sequence_checker_test.cpp
)
target_link_libraries(datara_tests PRIVATE datara GTest::gmock_main)
target_compile_definitions(datara_tests PRIVATE DATARA_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
datara_set_options(datara_tests)
gtest_discover_tests(datara_tests)
