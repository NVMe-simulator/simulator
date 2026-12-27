#pragma once

#include <src/utils/generic/int_types.h>

namespace NSimulator {

struct TSsdConfig {
    usize LogicalPageSize = 4096;
    usize PhysicalPageSize = 4096;
};

}  // namespace NSimulator
