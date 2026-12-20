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
    void Transfer(EDirection direction, size_t bytes);
};

}  // namespace NSimulator
