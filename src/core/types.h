#pragma once

#include <chrono>

#include <src/utils/int_types.h>

using LogicalAddr = NSimulator::ui64;
using PhysicalAddr = NSimulator::ui64;
using BlockAddr = NSimulator::ui64;

using TLatency = std::chrono::nanoseconds;
