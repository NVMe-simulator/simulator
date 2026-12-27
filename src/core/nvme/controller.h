#pragma once

#include <src/core/event_loop/event_loop.h>
#include <src/core/interface/pcie/transfer.h>
#include <src/core/interface/queues.h>
#include <src/core/nvme/ftl/ftl.h>
#include <src/core/nvme/scheduler/scheduler.h>
#include <src/core/simulation_context.h>
#include <src/utils/generic/int_types.h>

namespace NSimulator {

class TController {
public:
    TController(TNvmeQueues& queues, TSimulationContext context);

    // TODO(nvme): Model doorbell notifications
    TOperation<> ProcessOne();

private:
    TNvmeQueues& Queues_;
    usize PageSize_;
    TPcieTransfer Pcie_;
    TFtl Ftl_;
    TFlashScheduler Scheduler_;
};

}  // namespace NSimulator
