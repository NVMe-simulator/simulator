#include "transfer.h"

#include <src/utils/macro/macro.h>

#include <src/core/stats/latency/manager.h>

namespace NSimulator {

void TPcieTransfer::Transfer(EDirection, std::size_t bytes) {
    NStats::TLatencyManager::Instance().WaitForEach(ELatencyType::kPcieTransfer, bytes);
}

}  // namespace NSimulator
