#include "controller.h"

#include <functional>

#include <src/core/page.h>
#include <src/core/stats/latency/manager.h>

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

    Pcie_.Transfer(EDirection::ToDevice, kSqEntryBytes);
    auto status = ECompletionStatus::Error;

    const auto count = command->BlockCount;
    if (count > 0 && count <= kMaxBlocks) {
        const auto bytes = static_cast<std::size_t>(count) * kPageSize;
        const auto processPages = [&](auto operation) {
            auto nandWait = NStats::TLatencyManager::Instance().WaitOnScopeExit();
            for (std::uint64_t i = 0; i < count; ++i) {
                const auto translation = Ftl_.Translate(command->FirstLba + i);
                std::invoke(operation, Scheduler_, translation.Address, nandWait);
            }
        };

        switch (command->Opcode) {
            case EOpcode::Read:
                processPages(&TFlashScheduler::Read);
                Pcie_.Transfer(EDirection::ToHost, bytes);
                status = ECompletionStatus::Success;
                break;

            case EOpcode::Write:
                Pcie_.Transfer(EDirection::ToDevice, bytes);
                processPages(&TFlashScheduler::Program);
                status = ECompletionStatus::Success;
                break;
        }
    }

    Pcie_.Transfer(EDirection::ToHost, kCqEntryBytes);
    Queues_.Completion.Post(status);
}

}  // namespace NSimulator
