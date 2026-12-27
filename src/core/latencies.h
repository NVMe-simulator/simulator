#pragma once

#include "types.h"
#include <src/utils/generic/int_types.h>

namespace NSimulator {

struct TLatencies {
    ui64 PcieBytesPerSecond = 1'000'000'000;
    TDuration NandRead = TDuration::zero();
    TDuration NandProgram = TDuration::zero();
    TDuration NandErase = TDuration::zero();
};

}  // namespace NSimulator
