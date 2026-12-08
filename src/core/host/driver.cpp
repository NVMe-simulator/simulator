#include "driver.h"

#include <src/utils/macro/macro.h>

namespace NSimulator {

TDriver::TDriver(TNvmeQueues& queues) : Queues_(queues) {
}

void TDriver::Submit(TIoCommand command) {
    Queues_.Submission.Submit(command);
}

void TDriver::Complete() {
    ENSURE(Queues_.Completion.Poll() == ECompletionStatus::Success, "NVMe command failed");
}

}  // namespace NSimulator
