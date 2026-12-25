#include "ssd.h"

#include <thread>

namespace NSimulator {

TSsd::TSsd(TSsdConfig config) : Controller_(Queues_, config) {
}

TIoResult TSsd::Read(TLogicalAddr firstLba, ui64 blockCount) {
    return Execute({EOpcode::Read, firstLba, blockCount});
}

TIoResult TSsd::Write(TLogicalAddr firstLba, ui64 blockCount) {
    return Execute({EOpcode::Write, firstLba, blockCount});
}

TIoResult TSsd::Execute(TIoCommand command) {
    const auto start = std::chrono::steady_clock::now();
    Driver_.Submit(command);

    const auto latency = Controller_.ProcessOne();
    std::this_thread::sleep_until(start + latency);

    return {Driver_.Complete(), latency};
}

}  // namespace NSimulator
