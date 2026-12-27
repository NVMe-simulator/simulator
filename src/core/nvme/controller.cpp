#include "controller.h"

#include <limits>

#include <src/utils/generic/int_types.h>
#include <src/utils/macro/macro.h>

namespace NSimulator {

TController::TController(TNvmeQueues& queues, TSimulationContext context)
    : Queues_(queues), PageSize_(context.Config.Ssd.LogicalPageSize), Pcie_(context), Scheduler_(context) {
    ENSURE(PageSize_ > 0, "Page size must be positive");
    // TODO(ftl): Support different logical and physical page sizes.
    ENSURE(PageSize_ == context.Config.Ssd.PhysicalPageSize, "Logical and physical page sizes must match");
}

TOperation<> TController::ProcessOne() {
    const auto command = Queues_.Submission.Fetch();
    if (!command) {
        co_return;
    }

    static constexpr usize kSqEntryBytes = 64;
    static constexpr usize kCqEntryBytes = 16;
    static constexpr ui64 kMaxBlocks = 65536;

    co_await Pcie_.Transfer(EDirection::ToDevice, kSqEntryBytes);
    auto status = ECompletionStatus::Error;

    const auto count = command->BlockCount;
    if (count > 0 && count <= kMaxBlocks && count <= std::numeric_limits<usize>::max() / PageSize_) {
        auto bytes = static_cast<usize>(count) * PageSize_;
        // TODO(flash): Pass all pages to the scheduler so it can run independently
        switch (command->Opcode) {
            case EOpcode::Read:
                for (ui64 i = 0; i < count; ++i) {
                    auto address = Ftl_.Translate({command->FirstLba.Value + i});
                    co_await Scheduler_.Read(address);
                }
                co_await Pcie_.Transfer(EDirection::ToHost, bytes);
                status = ECompletionStatus::Success;
                break;

            case EOpcode::Write:
                co_await Pcie_.Transfer(EDirection::ToDevice, bytes);
                for (ui64 i = 0; i < count; ++i) {
                    auto address = Ftl_.Translate({command->FirstLba.Value + i});
                    co_await Scheduler_.Program(address);
                }
                status = ECompletionStatus::Success;
                break;
        }
    }

    co_await Pcie_.Transfer(EDirection::ToHost, kCqEntryBytes);
    Queues_.Completion.Post(status);
}

}  // namespace NSimulator
