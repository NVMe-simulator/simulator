#pragma once

#include <src/core/types.h>
#include <src/utils/generic/int_types.h>

namespace NSimulator {

class TPcieTransfer {
public:
    TLatency HostToDevice(usize bytes);
    TLatency DeviceToHost(usize bytes);
};

}  // namespace NSimulator
