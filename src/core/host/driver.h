#pragma once

#include <src/core/interface/queues.h>

namespace NSimulator {

// TODO: Model the NVMe doorbell writes over PCIe
class TDriver {
public:
    explicit TDriver(TNvmeQueues& queues);

    void Submit(TIoCommand command);
    ECompletionStatus Complete();

private:
    TNvmeQueues& Queues_;
};

}  // namespace NSimulator
