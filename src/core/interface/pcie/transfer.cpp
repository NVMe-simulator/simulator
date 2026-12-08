#include "transfer.h"

#include <src/utils/macro/macro.h>

namespace NSimulator {

TLatency TPcieTransfer::Transfer(EDirection, std::size_t bytes) {
    // TODO(pcie): calibrate bandwidth for each direction
    constexpr TLatency kPerByte{1};
    return kPerByte * static_cast<TLatency::rep>(bytes);
}

}  // namespace NSimulator
