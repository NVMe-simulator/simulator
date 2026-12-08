#include "queues.h"

namespace NSimulator {

void TNvmeQueues::Submit(TIoCommand command) {
    SubmissionQueue_.push(command);
}

std::optional<TIoCommand> TNvmeQueues::FetchSubmission() {
    if (SubmissionQueue_.empty()) {
        return std::nullopt;
    }
    const auto command = SubmissionQueue_.front();
    SubmissionQueue_.pop();
    return command;
}

void TNvmeQueues::PostCompletion(ECompletionStatus status) {
    CompletionQueue_.push(status);
}

std::optional<ECompletionStatus> TNvmeQueues::PollCompletion() {
    if (CompletionQueue_.empty()) {
        return std::nullopt;
    }
    const auto status = CompletionQueue_.front();
    CompletionQueue_.pop();
    return status;
}

}  // namespace NSimulator
