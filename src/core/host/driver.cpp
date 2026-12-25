#include "driver.h"

#include <src/utils/macro/macro.h>

namespace NSimulator {

TDriver::TDriver(TNvmeQueues& queues) : Queues_(queues) {
}

void TDriver::Submit(TIoCommand command) {
    Queues_.Submission.Submit(command);
}

ECompletionStatus TDriver::Complete() {
    // TODO: Wait for completion when asynchronous execution is supported
    return Queues_.Completion.Poll().value();
}

}  // namespace NSimulator
