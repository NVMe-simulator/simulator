#pragma once

#include <src/core/nvme/nand/device.h>
#include <src/core/types.h>

namespace NSimulator {

class TFlashScheduler {
public:
    void Read(PhysicalAddr address, NStats::TLatencyManager::TDeferredWait& wait);
    void Program(PhysicalAddr address, NStats::TLatencyManager::TDeferredWait& wait);
    void Erase(BlockAddr block, NStats::TLatencyManager::TDeferredWait& wait);

private:
    TNandDevice Device_;
};

}  // namespace NSimulator
