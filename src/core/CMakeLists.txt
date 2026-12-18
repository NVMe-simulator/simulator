target_sources(nvme_core PRIVATE ssd.cpp)

add_subdirectory(host)
add_subdirectory(interface)
add_subdirectory(stats)
add_subdirectory(nvme)
