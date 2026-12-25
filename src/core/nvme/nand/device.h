#pragma once

#include <src/core/types.h>

namespace NSimulator {

class TNandDevice {
public:
    TLatency Read(TPhysicalAddr address);
    TLatency Program(TPhysicalAddr address);
    TLatency Erase(TBlockAddr block);
};

}  // namespace NSimulator
