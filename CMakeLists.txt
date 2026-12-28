cmake_minimum_required(VERSION 3.24)
project(nvme_simulator LANGUAGES CXX)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "Use an out-of-source build: cmake --preset dev")
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    add_compile_options("-fmacro-prefix-map=${PROJECT_SOURCE_DIR}/=")
endif()

include(CTest)
if(BUILD_TESTING)
    include(FetchContent)
    set(BUILD_GMOCK OFF)
    set(INSTALL_GTEST OFF)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG 063de7e9578f82b369302001269680b4b1553359 # v1.18.0
    )
    FetchContent_MakeAvailable(googletest)
    include(GoogleTest)
endif()

add_subdirectory(src)
add_subdirectory(app)

find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)

add_custom_target(lint
    COMMAND "${CMAKE_COMMAND}" -E env "CXX=${CMAKE_CXX_COMPILER}"
        "${Python3_EXECUTABLE}" tools/lint.py
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    VERBATIM)
add_custom_target(format
    COMMAND "${Python3_EXECUTABLE}" tools/lint.py --format
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    VERBATIM)
