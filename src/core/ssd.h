#pragma once

#include "ssd_config.h"
#include "types.h"
#include <src/core/host/driver.h>
#include <src/core/interface/command.h>
#include <src/core/nvme/controller.h>
#include <src/utils/generic/int_types.h>
#include <src/utils/generic/non_copyable.h>

namespace NSimulator {

struct TIoResult {
    ECompletionStatus Status;
    TLatency Latency;
};

class TSsd : private TNonCopyable {
public:
    explicit TSsd(TSsdConfig config = {});

    TIoResult Read(TLogicalAddr firstLba, ui64 blockCount);
    TIoResult Write(TLogicalAddr firstLba, ui64 blockCount);

private:
    TIoResult Execute(TIoCommand command);

    TNvmeQueues Queues_;
    TDriver Driver_{Queues_};
    TController Controller_;
};

}  // namespace NSimulator
