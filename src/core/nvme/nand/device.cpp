#include "device.h"

namespace NSimulator {

// TODO(nand): calibrate array timings
TLatency TNandDevice::Read(TPhysicalAddr) {
    return std::chrono::microseconds{50};
}
TLatency TNandDevice::Program(TPhysicalAddr) {
    return std::chrono::microseconds{200};
}
TLatency TNandDevice::Erase(TBlockAddr) {
    return std::chrono::milliseconds{2};
}

}  // namespace NSimulator
