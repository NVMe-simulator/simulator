add_executable(nvme_simulator main.cpp)
target_link_libraries(nvme_simulator PRIVATE nvme_core)

set_target_properties(nvme_simulator PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
