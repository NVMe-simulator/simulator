#include "scheduler.h"

namespace NSimulator {

// TODO(flash): Dispatch each operation when its channel is free
void TFlashScheduler::Read(PhysicalAddr address) {
    Device_.Read(address);
}
void TFlashScheduler::Program(PhysicalAddr address) {
    Device_.Program(address);
}
void TFlashScheduler::Erase(BlockAddr block) {
    Device_.Erase(block);
}

}  // namespace NSimulator
