#pragma once

#include <src/core/types.h>
#include <src/utils/int_types.h>

namespace NSimulator {

enum class EDirection {
    ToHost,
    ToDevice
};

class TPcieTransfer {
public:
    TLatency Transfer(EDirection direction, usize bytes);
};

}  // namespace NSimulator
