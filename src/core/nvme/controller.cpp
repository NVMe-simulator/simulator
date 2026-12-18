#include "controller.h"

#include <limits>

#include <src/core/page.h>

namespace NSimulator {

TController::TController(TNvmeQueues& queues) : Queues_(queues) {
}

void TController::ProcessOne() {
    const auto command = Queues_.Submission.Fetch();
    if (!command) {
        return;
    }

    static constexpr std::size_t kSqEntryBytes = 64;
    static constexpr std::size_t kCqEntryBytes = 16;
    static constexpr std::uint64_t kMaxBlocks = 65536;

    auto status = ECompletionStatus::Error;

    const auto count = command->BlockCount;
    if (count > 0 && count <= kMaxBlocks) {
        const auto bytes = static_cast<std::size_t>(count) * kPageSize;

        switch (command->Opcode) {
            case EOpcode::Read:
                for (uint64_t i = 0; i < count; ++i) {
                    const auto translation = Ftl_.Translate(command->FirstLba + i);
                    Scheduler_.Read(translation.Address);
                }

                status = ECompletionStatus::Success;
                break;

            case EOpcode::Write:
                for (std::uint64_t i = 0; i < count; ++i) {
                    const auto translation = Ftl_.Translate(command->FirstLba + i);
                    Scheduler_.Program(translation.Address);
                }
                status = ECompletionStatus::Success;
                break;
        }
    }

    Pcie_.Transfer(EDirection::ToHost, kCqEntryBytes);
    Queues_.Completion.Post(status);
}

}  // namespace NSimulator
