#pragma once

#include <src/utils/generic/int_types.h>

namespace NSimulator {

// TODO: Load the configuration from TOML outside the simulator core
struct TSsdConfig {
    usize LogicalPageSize = 4096;
    usize PhysicalPageSize = 4096;
};

}  // namespace NSimulator
