#include "device.h"

namespace NSimulator {

// TODO(nand): calibrate array timings
TLatency TNandDevice::Read(PhysicalAddr) {
    return std::chrono::microseconds{50};
}
TLatency TNandDevice::Program(PhysicalAddr) {
    return std::chrono::microseconds{200};
}
TLatency TNandDevice::Erase(BlockAddr) {
    return std::chrono::milliseconds{2};
}

}  // namespace NSimulator
