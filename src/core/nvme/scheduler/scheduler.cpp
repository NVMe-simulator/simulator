#include "scheduler.h"

namespace NSimulator {

// TODO(flash): Dispatch each operation when its channel is free
TLatency TFlashScheduler::Read(TPhysicalAddr address) {
    return Device_.Read(address);
}
TLatency TFlashScheduler::Program(TPhysicalAddr address) {
    return Device_.Program(address);
}
TLatency TFlashScheduler::Erase(TBlockAddr block) {
    return Device_.Erase(block);
}

}  // namespace NSimulator
