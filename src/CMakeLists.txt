add_library(nvme_core STATIC simulator.cpp)
target_include_directories(nvme_core PUBLIC "${PROJECT_SOURCE_DIR}")

add_subdirectory(config)
add_subdirectory(stats)
add_subdirectory(utils)
add_subdirectory(core)

target_link_libraries(nvme_core PRIVATE nvme_config)

if(BUILD_TESTING)
    add_executable(simulator_tests tests/tests.cpp)
    target_link_libraries(simulator_tests PRIVATE nvme_core GTest::gtest_main)
    gtest_discover_tests(simulator_tests)
endif()
