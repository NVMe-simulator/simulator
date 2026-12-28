add_library(nvme_config STATIC config.cpp)
target_include_directories(nvme_config PUBLIC "${PROJECT_SOURCE_DIR}")

include(FetchContent)

FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG v3.5.1
)

FetchContent_MakeAvailable(tomlplusplus)

target_link_libraries(nvme_config PRIVATE tomlplusplus::tomlplusplus)

if(BUILD_TESTING)
    configure_file(tests/test_config.h.in test_config.h @ONLY)

    add_executable(config_tests tests/tests.cpp)
    target_include_directories(config_tests PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
    target_link_libraries(config_tests PRIVATE nvme_config GTest::gtest_main)
    gtest_discover_tests(config_tests)
endif()
