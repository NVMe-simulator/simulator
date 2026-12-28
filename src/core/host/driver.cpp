#include "driver.h"

namespace NSimulator {

TDriver::TDriver(TNvmeQueues& queues, usize pageSize) : Queues_(queues), PageSize_(pageSize) {
}

void TDriver::Submit(EOpcode opcode, usize count, ui64 offset) {
    TLogicalAddr firstLba{offset / PageSize_};
    auto blockCount = count == 0 ? 0 : (offset + count - 1) / PageSize_ - firstLba.Value + 1;
    Queues_.Submission.Submit({opcode, firstLba, blockCount});
}

ECompletionStatus TDriver::Complete() {
    return Queues_.Completion.Poll().value();
}

}  // namespace NSimulator
