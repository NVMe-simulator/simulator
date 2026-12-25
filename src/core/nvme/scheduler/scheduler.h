#pragma once

#include <src/core/nvme/nand/device.h>
#include <src/core/types.h>

namespace NSimulator {

class TFlashScheduler {
public:
    TLatency Read(TPhysicalAddr address);
    TLatency Program(TPhysicalAddr address);
    TLatency Erase(TBlockAddr block);

private:
    TNandDevice Device_;
};

}  // namespace NSimulator
