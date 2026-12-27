#include "transfer.h"

#include <src/utils/macro/macro.h>

namespace NSimulator {

TPcieTransfer::TPcieTransfer(TSimulationContext context) : Context_(context) {
}

TOperation<> TPcieTransfer::Transfer(EDirection, usize bytes) {
    // TODO(pcie): calibrate bandwidth for each direction
    auto bandwidth = Context_.Config.Latencies.PcieBytesPerSecond;
    ENSURE(bandwidth > 0, "PCIe bandwidth must be positive");
    auto time = (static_cast<ui128>(bytes) * TDuration::period::den + bandwidth - 1) / bandwidth;
    ENSURE(time <= TDuration::max().count(), "PCIe transfer takes too long");
    co_await Context_.Loop.Sleep(TDuration(static_cast<i64>(time)));
}

}  // namespace NSimulator
