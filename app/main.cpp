#include <iostream>

#include <src/core/ssd.h>

int main() {
    NSimulator::TSsd ssd;
    const NSimulator::TLogicalAddr firstLba{100};
    const auto write = ssd.Write(firstLba, 2);
    if (write.Status != NSimulator::ECompletionStatus::Success) {
        std::cerr << "NVMe write failed\n";
        return 1;
    }
    const auto read = ssd.Read(firstLba, 2);
    if (read.Status != NSimulator::ECompletionStatus::Success) {
        std::cerr << "NVMe read failed\n";
        return 1;
    }
    std::cout << "Modeled latency for two blocks: write " << write.Latency.count() << " ns, read "
              << read.Latency.count() << " ns\n";
}
