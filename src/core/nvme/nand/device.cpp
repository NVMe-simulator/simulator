#include "device.h"

namespace NSimulator {

// TODO(nand): calibrate array timings
void TNandDevice::Read(PhysicalAddr, NStats::TLatencyManager::TDeferredWait& wait) {
    wait.AddLatency(ELatencyType::NandRead);
}

void TNandDevice::Program(PhysicalAddr, NStats::TLatencyManager::TDeferredWait& wait) {
    wait.AddLatency(ELatencyType::NandProgram);
}

void TNandDevice::Erase(BlockAddr, NStats::TLatencyManager::TDeferredWait& wait) {
    wait.AddLatency(ELatencyType::NandErase);
}

}  // namespace NSimulator
