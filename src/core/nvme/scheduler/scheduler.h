#pragma once

#include <src/core/nvme/nand/device.h>
#include <src/core/types.h>

namespace NSimulator {

class TFlashScheduler {
public:
    TLatency Read(PhysicalAddr address);
    TLatency Program(PhysicalAddr address);
    TLatency Erase(BlockAddr block);

private:
    TNandDevice Device_;
};

}  // namespace NSimulator
