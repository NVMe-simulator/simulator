#include "transfer.h"

namespace NSimulator {
namespace {

TLatency TransferLatency(usize bytes) {
    // TODO(pcie): calibrate bandwidth for each direction
    constexpr TLatency kPerByte{1};
    return kPerByte * static_cast<TLatency::rep>(bytes);
}

}  // namespace

TLatency TPcieTransfer::HostToDevice(usize bytes) {
    return TransferLatency(bytes);
}

TLatency TPcieTransfer::DeviceToHost(usize bytes) {
    return TransferLatency(bytes);
}

}  // namespace NSimulator
