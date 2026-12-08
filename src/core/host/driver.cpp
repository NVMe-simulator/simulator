#include "driver.h"

#include <src/utils/macro/macro.h>

namespace NSimulator {

TDriver::TDriver(TNvmeQueues& queues) : Queues_(queues) {
}

void TDriver::Submit(TIoCommand command) {
    Queues_.Submit(command);
}

void TDriver::Complete() {
    ENSURE(Queues_.PollCompletion() == ECompletionStatus::Success, "NVMe command failed");
}

}  // namespace NSimulator
