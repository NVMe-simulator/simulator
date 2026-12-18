#include <chrono>
#include <iostream>

#include <src/core/ssd.h>
#include <src/core/stats/latency/manager.h>

int main() {
    NSimulator::TSsd ssd;
    auto& timer = NSimulator::NStats::TLatencyManager::Instance();

    timer.StartTimekeeping();
    ssd.Write(100, 2);
    const auto write = std::chrono::duration_cast<std::chrono::nanoseconds>(timer.CurrentRunDuration());

    timer.StartTimekeeping();
    ssd.Read(100, 2);
    const auto read = std::chrono::duration_cast<std::chrono::nanoseconds>(timer.CurrentRunDuration());

    std::cout << "Elapsed time for two blocks: write " << write.count() << " ns, read " << read.count() << " ns\n";
}
