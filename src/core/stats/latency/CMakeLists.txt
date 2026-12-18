target_sources(nvme_stats PRIVATE manager.cpp)

include(FetchContent)

FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG v3.5.1
)

FetchContent_MakeAvailable(tomlplusplus)

target_link_libraries(nvme_stats PRIVATE tomlplusplus::tomlplusplus)

if(BUILD_TESTING)
    configure_file(tests/test_config.h.in test_config.h @ONLY)
    add_executable(latency_manager_tests tests/tests.cpp)
    target_include_directories(latency_manager_tests PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
    target_link_libraries(latency_manager_tests PRIVATE
        nvme_stats
        tomlplusplus::tomlplusplus
        GTest::gtest_main
    )
    gtest_discover_tests(latency_manager_tests)
endif()
