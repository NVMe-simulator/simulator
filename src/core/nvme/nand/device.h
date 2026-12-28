#pragma once

#include <src/core/event_loop/event_loop.h>
#include <src/core/simulation_context.h>
#include <src/core/types.h>

namespace NSimulator {

class TNandDevice {
public:
    explicit TNandDevice(TSimulationContext context);

    TOperation<> Read(TPhysicalAddr address);
    TOperation<> Program(TPhysicalAddr address);
    TOperation<> Erase(TBlockAddr block);

private:
    TSimulationContext Context_;
};

}  // namespace NSimulator
