add_executable(nvme_simulator main.cpp)
target_link_libraries(nvme_simulator PRIVATE nvme_core)
target_compile_definitions(nvme_simulator PRIVATE NVME_DEFAULT_CONFIG="${CMAKE_CURRENT_SOURCE_DIR}/config/default.toml")

set_target_properties(nvme_simulator PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
