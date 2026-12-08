#include "scheduler.h"

namespace NSimulator {

// TODO(flash): Dispatch each operation when its channel is free
TLatency TFlashScheduler::Read(PhysicalAddr address) {
    return Device_.Read(address);
}
TLatency TFlashScheduler::Program(PhysicalAddr address) {
    return Device_.Program(address);
}
TLatency TFlashScheduler::Erase(BlockAddr block) {
    return Device_.Erase(block);
}

}  // namespace NSimulator
