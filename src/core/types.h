#pragma once

#include <chrono>

#include <src/utils/generic/int_types.h>

namespace NSimulator {

struct TLogicalAddr {
    ui64 Value;
};

struct TPhysicalAddr {
    ui64 Value;
};

struct TBlockAddr {
    ui64 Value;
};

using TDuration = std::chrono::nanoseconds;

}  // namespace NSimulator
