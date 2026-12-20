#include "scheduler.h"

namespace NSimulator {

// TODO(flash): Dispatch each operation when its channel is free
void TFlashScheduler::Read(PhysicalAddr address, NStats::TLatencyManager::TDeferredWait& wait) {
    Device_.Read(address, wait);
}

void TFlashScheduler::Program(PhysicalAddr address, NStats::TLatencyManager::TDeferredWait& wait) {
    Device_.Program(address, wait);
}

void TFlashScheduler::Erase(BlockAddr block, NStats::TLatencyManager::TDeferredWait& wait) {
    Device_.Erase(block, wait);
}

}  // namespace NSimulator
