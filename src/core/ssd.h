#pragma once

#include "simulation_context.h"
#include <src/core/event_loop/event_loop.h>
#include <src/core/host/driver.h>
#include <src/core/interface/command.h>
#include <src/core/nvme/controller.h>
#include <src/utils/generic/int_types.h>
#include <src/utils/generic/non_copyable.h>

namespace NSimulator {

class TSsd : private TNonCopyable {
public:
    explicit TSsd(TSimulationContext context);

    TOperation<ECompletionStatus> Read(usize count, ui64 offset);
    TOperation<ECompletionStatus> Write(usize count, ui64 offset);

private:
    TOperation<ECompletionStatus> Execute(EOpcode opcode, usize count, ui64 offset);

    TNvmeQueues Queues_;
    TDriver Driver_;
    TController Controller_;
};

}  // namespace NSimulator
