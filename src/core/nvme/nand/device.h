#pragma once

#include <src/core/stats/latency/manager.h>
#include <src/core/types.h>

namespace NSimulator {

class TNandDevice {
public:
    void Read(PhysicalAddr address, NStats::TLatencyManager::TDeferredWait& wait);
    void Program(PhysicalAddr address, NStats::TLatencyManager::TDeferredWait& wait);
    void Erase(BlockAddr block, NStats::TLatencyManager::TDeferredWait& wait);
};

}  // namespace NSimulator
