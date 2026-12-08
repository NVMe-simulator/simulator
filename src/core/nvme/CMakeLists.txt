target_sources(nvme_core PRIVATE controller.cpp)

add_subdirectory(ftl)
add_subdirectory(scheduler)
add_subdirectory(nand)
