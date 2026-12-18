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

    # NoSleepMode changes both TLatencyManager's layout and its implementation.
    foreach(target IN ITEMS latency_manager_tests latency_manager_no_sleep_tests)
        add_executable(${target} tests/tests.cpp manager.cpp)
        target_include_directories(${target} PRIVATE "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
        target_link_libraries(${target} PRIVATE tomlplusplus::tomlplusplus GTest::gtest_main)
    endforeach()

    target_compile_options(latency_manager_tests PRIVATE "$<IF:$<CXX_COMPILER_ID:MSVC>,/U,-U>NoSleepMode")
    target_compile_definitions(latency_manager_no_sleep_tests PRIVATE NoSleepMode)
    add_dependencies(latency_manager_tests latency_manager_no_sleep_tests)

    gtest_discover_tests(latency_manager_tests TEST_PREFIX "Sleep.")
    gtest_discover_tests(latency_manager_no_sleep_tests TEST_PREFIX "NoSleepMode.")
endif()
