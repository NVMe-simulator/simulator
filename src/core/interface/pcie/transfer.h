#pragma once

#include <cstddef>

#include <src/core/types.h>

namespace NSimulator {

enum class EDirection {
    ToHost,
    ToDevice
};

class TPcieTransfer {
public:
    TLatency Transfer(EDirection direction, size_t bytes);
};

}  // namespace NSimulator
