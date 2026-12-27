#pragma once

#include <src/config/config.h>

namespace NSimulator {

class TEventLoop;

struct TSimulationContext {
    TEventLoop& Loop;
    const TConfig& Config;
};

}  // namespace NSimulator
