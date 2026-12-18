add_library(latency_manager STATIC)
target_include_directories(latency_manager PUBLIC "${PROJECT_SOURCE_DIR}")

add_library(nvme_core STATIC)
target_include_directories(nvme_core PUBLIC "${PROJECT_SOURCE_DIR}")

add_subdirectory(utils)
add_subdirectory(core)
