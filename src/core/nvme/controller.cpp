#include "controller.h"

#include <limits>

#include <src/utils/generic/int_types.h>
#include <src/utils/macro/macro.h>

namespace NSimulator {

namespace {

// NVMe Read and Write encode the block count minus one in the 16-bit NLB field.
constexpr ui64 kMaxBlocks = 65536;

}  // namespace

TController::TController(TNvmeQueues& queues, TSsdConfig config) : Queues_(queues), Config_(config) {
    ENSURE(config.LogicalPageSize > 0, "Page size must be positive");
    // TODO(ftl): Support mappings between different logical and physical page sizes.
    ENSURE(config.LogicalPageSize == config.PhysicalPageSize, "Logical and physical page sizes must match");
}

TLatency TController::ProcessOne() {
    const auto command = Queues_.Submission.Fetch();
    if (!command) {
        return TLatency::zero();
    }

    static constexpr usize kSqEntryBytes = 64;
    static constexpr usize kCqEntryBytes = 16;

    auto latency = Pcie_.HostToDevice(kSqEntryBytes);
    auto status = ECompletionStatus::Error;

    const auto count = command->BlockCount;
    if (count > 0 && count <= kMaxBlocks) {
        const auto bytes = static_cast<usize>(count) * Config_.LogicalPageSize;

        switch (command->Opcode) {
            case EOpcode::Read:
                for (ui64 i = 0; i < count; ++i) {
                    const auto translation = Ftl_.Translate({command->FirstLba.Value + i});
                    latency += translation.Latency;
                    latency += Scheduler_.Read(translation.Address);
                }

                latency += Pcie_.DeviceToHost(bytes);
                status = ECompletionStatus::Success;
                break;

            case EOpcode::Write:
                latency += Pcie_.HostToDevice(bytes);

                for (ui64 i = 0; i < count; ++i) {
                    const auto translation = Ftl_.Translate({command->FirstLba.Value + i});
                    latency += translation.Latency;
                    latency += Scheduler_.Program(translation.Address);
                }
                status = ECompletionStatus::Success;
                break;
        }
    }

    latency += Pcie_.DeviceToHost(kCqEntryBytes);
    Queues_.Completion.Post(status);

    return latency;
}

}  // namespace NSimulator
