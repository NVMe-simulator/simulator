#include "controller.h"

#include <limits>

#include <src/core/page.h>

namespace NSimulator {

TController::TController(TNvmeQueues& queues) : Queues_(queues) {
}

TLatency TController::ProcessOne() {
    const auto command = Queues_.Submission.Fetch();
    if (!command) {
        return TLatency::zero();
    }

    static constexpr std::size_t kSqEntryBytes = 64;
    static constexpr std::size_t kCqEntryBytes = 16;
    static constexpr std::uint64_t kMaxBlocks = 65536;

    auto latency = Pcie_.Transfer(EDirection::ToDevice, kSqEntryBytes);
    auto status = ECompletionStatus::Error;

    const auto count = command->BlockCount;
    if (count > 0 && count <= kMaxBlocks) {
        const auto bytes = static_cast<std::size_t>(count) * kPageSize;

        switch (command->Opcode) {
            case EOpcode::Read:
                for (uint64_t i = 0; i < count; ++i) {
                    const auto translation = Ftl_.Translate(command->FirstLba + i);
                    latency += translation.Latency;
                    latency += Scheduler_.Read(translation.Address);
                }

                latency += Pcie_.Transfer(EDirection::ToHost, bytes);
                status = ECompletionStatus::Success;
                break;

            case EOpcode::Write:
                latency += Pcie_.Transfer(EDirection::ToDevice, bytes);

                for (std::uint64_t i = 0; i < count; ++i) {
                    const auto translation = Ftl_.Translate(command->FirstLba + i);
                    latency += translation.Latency;
                    latency += Scheduler_.Program(translation.Address);
                }
                status = ECompletionStatus::Success;
                break;
        }
    }

    latency += Pcie_.Transfer(EDirection::ToHost, kCqEntryBytes);
    Queues_.Completion.Post(status);

    return latency;
}

}  // namespace NSimulator
