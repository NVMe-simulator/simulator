#pragma once

#include <chrono>
#include <cstdint>

using LogicalAddr = std::uint64_t;
using PhysicalAddr = std::uint64_t;
using BlockAddr = std::uint64_t;

using TLatency = std::chrono::nanoseconds;
