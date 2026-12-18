#include "ssd.h"

#include <thread>

namespace NSimulator {

void TSsd::Read(LogicalAddr firstLba, uint64_t blockCount) {
    Execute({EOpcode::Read, firstLba, blockCount});
}

void TSsd::Write(LogicalAddr firstLba, uint64_t blockCount) {
    Execute({EOpcode::Write, firstLba, blockCount});
}

void TSsd::Execute(TIoCommand command) {
    const auto start = std::chrono::steady_clock::now();
    Driver_.Submit(command);

    Controller_.ProcessOne();

    Driver_.Complete();
}

}  // namespace NSimulator
