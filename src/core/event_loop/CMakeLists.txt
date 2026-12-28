target_sources(nvme_core PRIVATE event_loop.cpp time_synchronizer.cpp)

include(FetchContent)
set(SKIP_TESTS ON)
set(SKIP_EXAMPLES ON)
FetchContent_Declare(
    corral
    GIT_REPOSITORY https://github.com/hudson-trading/corral.git
    GIT_TAG 35b2324cb43dc7e341a171d31ecce76cd59a4255
)
FetchContent_MakeAvailable(corral)

target_link_libraries(nvme_core PUBLIC corral::corral)

if(BUILD_TESTING)
    add_executable(event_loop_tests tests/tests.cpp)
    target_link_libraries(event_loop_tests PRIVATE nvme_core GTest::gtest_main)
    gtest_discover_tests(event_loop_tests)
endif()
