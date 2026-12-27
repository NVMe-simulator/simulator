#pragma once

#include <src/core/event_loop/event_loop.h>
#include <src/core/nvme/nand/device.h>
#include <src/core/simulation_context.h>
#include <src/core/types.h>

namespace NSimulator {

class TFlashScheduler {
public:
    explicit TFlashScheduler(TSimulationContext context);

    TOperation<> Read(TPhysicalAddr address);
    TOperation<> Program(TPhysicalAddr address);
    TOperation<> Erase(TBlockAddr block);

private:
    TNandDevice Device_;
};

}  // namespace NSimulator
