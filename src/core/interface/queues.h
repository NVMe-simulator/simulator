#pragma once

#include <optional>
#include <queue>

#include "command.h"

namespace NSimulator {

// TODO: Model the SQ and CQ as ring buffers
class TSubmissionQueue {
public:
    void Submit(TIoCommand command);
    std::optional<TIoCommand> Fetch();

private:
    std::queue<TIoCommand> Commands_;
};

class TCompletionQueue {
public:
    void Post(ECompletionStatus status);
    std::optional<ECompletionStatus> Poll();

private:
    std::queue<ECompletionStatus> Completions_;
};

// TODO: do tasks mapping between host and nvme
struct TNvmeQueues {
    TSubmissionQueue Submission;
    TCompletionQueue Completion;
};

}  // namespace NSimulator
