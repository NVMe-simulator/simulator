#include "ssd.h"

#include <thread>

namespace NSimulator {

TLatency TSsd::Read(LogicalAddr firstLba, uint64_t blockCount) {
    return Execute({EOpcode::Read, firstLba, blockCount});
}

TLatency TSsd::Write(LogicalAddr firstLba, uint64_t blockCount) {
    return Execute({EOpcode::Write, firstLba, blockCount});
}

TLatency TSsd::Execute(TIoCommand command) {
    const auto start = std::chrono::steady_clock::now();
    Driver_.Submit(command);

    const auto latency = Controller_.ProcessOne();
    std::this_thread::sleep_until(start + latency);

    Driver_.Complete();
    return latency;
}

}  // namespace NSimulator
