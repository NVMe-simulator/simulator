#pragma once

#include <src/core/interface/queues.h>

namespace NSimulator {

// TODO: Model the NVMe doorbell writes over PCIe
class TDriver {
public:
    explicit TDriver(TNvmeQueues& queues);

    // TODO: Split requests into commands that fit both the NVMe NLB limit and the device's maximum transfer size
    void Submit(TIoCommand command);
    ECompletionStatus Complete();

private:
    TNvmeQueues& Queues_;
};

}  // namespace NSimulator
