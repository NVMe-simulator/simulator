#include "transfer.h"

#include <src/core/stats/latency/manager.h>

namespace NSimulator {

void TPcieTransfer::Transfer(EDirection, std::size_t bytes) {
    NStats::TLatencyManager::Instance().WaitForEach(ELatencyType::PcieTransfer, bytes);
}

}  // namespace NSimulator
