#pragma once

#include <src/core/event_loop/event_loop.h>
#include <src/core/simulation_context.h>
#include <src/utils/generic/int_types.h>

namespace NSimulator {

enum class EDirection {
    ToHost,
    ToDevice
};

class TPcieTransfer {
public:
    explicit TPcieTransfer(TSimulationContext context);

    TOperation<> Transfer(EDirection direction, usize bytes);

private:
    TSimulationContext Context_;
};

}  // namespace NSimulator
