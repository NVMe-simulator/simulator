#include "scheduler.h"

namespace NSimulator {

// TODO(flash): Dispatch each operation when its channel is free
// TODO(flash): Try Acquire/Release if we don't know when a resource will be free.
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
