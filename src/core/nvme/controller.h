#pragma once

#include <src/core/interface/pcie/transfer.h>
#include <src/core/interface/queues.h>
#include <src/core/nvme/ftl/ftl.h>
#include <src/core/nvme/scheduler/scheduler.h>
#include <src/core/ssd_config.h>
#include <src/core/types.h>

namespace NSimulator {

class TController {
public:
    explicit TController(TNvmeQueues& queues, TSsdConfig config = {});

    // TODO(nvme): Model doorbell notifications
    TLatency ProcessOne();

private:
    TNvmeQueues& Queues_;
    TSsdConfig Config_;
    TPcieTransfer Pcie_;
    TFtl Ftl_;
    TFlashScheduler Scheduler_;
};

}  // namespace NSimulator
