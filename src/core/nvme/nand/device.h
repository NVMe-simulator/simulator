#pragma once

#include <src/core/types.h>

namespace NSimulator {

class TNandDevice {
public:
    TLatency Read(PhysicalAddr address);
    TLatency Program(PhysicalAddr address);
    TLatency Erase(BlockAddr block);
};

}  // namespace NSimulator
