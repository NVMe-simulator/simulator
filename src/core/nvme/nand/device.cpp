#include "device.h"

#include <src/core/stats/latency/manager.h>

namespace NSimulator {

// TODO(nand): calibrate array timings
void TNandDevice::Read(PhysicalAddr) {
    NStats::TLatencyManager::Instance().Wait(ELatencyType::kNandRead);
}

void TNandDevice::Program(PhysicalAddr) {
    NStats::TLatencyManager::Instance().Wait(ELatencyType::kNandProgram);
}

void TNandDevice::Erase(BlockAddr) {
    NStats::TLatencyManager::Instance().Wait(ELatencyType::kNandErase);
}

}  // namespace NSimulator
