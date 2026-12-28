#include "scheduler.h"

namespace NSimulator {

TFlashScheduler::TFlashScheduler(TSimulationContext context) : Device_(context) {
}

// TODO(flash): Dispatch each operation when its channel is free
// TODO(flash): Try Acquire/Release if we don't know when a resource will be free.
TOperation<> TFlashScheduler::Read(TPhysicalAddr address) {
    return Device_.Read(address);
}

TOperation<> TFlashScheduler::Program(TPhysicalAddr address) {
    return Device_.Program(address);
}

TOperation<> TFlashScheduler::Erase(TBlockAddr block) {
    return Device_.Erase(block);
}

}  // namespace NSimulator
