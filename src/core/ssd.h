#pragma once

#include <stdint.h>

#include "types.h"
#include <src/core/host/driver.h>
#include <src/core/nvme/controller.h>
#include <src/utils/generic/non_copyable.h>

namespace NSimulator {

class TSsd : private TNonCopyable {
public:
    TSsd() = default;

    TLatency Read(LogicalAddr firstLba, uint64_t blockCount);
    TLatency Write(LogicalAddr firstLba, uint64_t blockCount);

private:
    TLatency Execute(TIoCommand command);

    TNvmeQueues Queues_;
    TDriver Driver_{Queues_};
    TController Controller_{Queues_};
};

}  // namespace NSimulator
