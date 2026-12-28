#pragma once

#include <src/core/interface/queues.h>
#include <src/utils/generic/int_types.h>

namespace NSimulator {

// TODO: Model the NVMe doorbell writes over PCIe
class TDriver {
public:
    TDriver(TNvmeQueues& queues, usize pageSize);

    void Submit(EOpcode opcode, usize count, ui64 offset);
    ECompletionStatus Complete();

private:
    TNvmeQueues& Queues_;
    usize PageSize_;
};

}  // namespace NSimulator
