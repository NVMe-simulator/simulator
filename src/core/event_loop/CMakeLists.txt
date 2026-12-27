target_sources(nvme_core PRIVATE event_loop.cpp time_synchronizer.cpp)

include(FetchContent)
set(BOOST_INCLUDE_LIBRARIES cobalt)
FetchContent_Declare(
    Boost
    URL https://github.com/boostorg/boost/releases/download/boost-1.88.0/boost-1.88.0-cmake.tar.xz
    URL_HASH SHA256=f48b48390380cfb94a629872346e3a81370dc498896f16019ade727ab72eb1ec
)
FetchContent_MakeAvailable(Boost)

target_link_libraries(nvme_core PUBLIC Boost::cobalt)

if(BUILD_TESTING)
    add_executable(event_loop_tests tests/tests.cpp)
    target_link_libraries(event_loop_tests PRIVATE nvme_core GTest::gtest_main)
    gtest_discover_tests(event_loop_tests)
endif()
