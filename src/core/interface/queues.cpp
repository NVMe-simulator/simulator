#include "queues.h"

namespace NSimulator {

void TSubmissionQueue::Submit(TIoCommand command) {
    Commands_.push(command);
}

std::optional<TIoCommand> TSubmissionQueue::Fetch() {
    if (Commands_.empty()) {
        return std::nullopt;
    }
    const auto command = Commands_.front();
    Commands_.pop();
    return command;
}

void TCompletionQueue::Post(ECompletionStatus status) {
    Completions_.push(status);
}

std::optional<ECompletionStatus> TCompletionQueue::Poll() {
    if (Completions_.empty()) {
        return std::nullopt;
    }
    const auto status = Completions_.front();
    Completions_.pop();
    return status;
}

}  // namespace NSimulator
