#pragma once

#include "types.h"
#include <src/core/host/driver.h>
#include <src/core/nvme/controller.h>
#include <src/utils/generic/non_copyable.h>
#include <src/utils/int_types.h>

namespace NSimulator {

class TSsd : private TNonCopyable {
public:
    TSsd() = default;

    TLatency Read(LogicalAddr firstLba, ui64 blockCount);
    TLatency Write(LogicalAddr firstLba, ui64 blockCount);

private:
    TLatency Execute(TIoCommand command);

    TNvmeQueues Queues_;
    TDriver Driver_{Queues_};
    TController Controller_{Queues_};
};

}  // namespace NSimulator
