#pragma once

#include <optional>
#include <queue>

#include "command.h"

namespace NSimulator {

// TODO: do tasks mapping between host and nvme
class TNvmeQueues {
public:
    // The host submits commands to the SQ and reads completions from the CQ
    void Submit(TIoCommand command);
    std::optional<ECompletionStatus> PollCompletion();

    // The controller fetches commands from the SQ and posts completions to the CQ
    std::optional<TIoCommand> FetchSubmission();
    void PostCompletion(ECompletionStatus status);

private:
    std::queue<TIoCommand> SubmissionQueue_;
    std::queue<ECompletionStatus> CompletionQueue_;
};

}  // namespace NSimulator
