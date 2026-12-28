#include <unistd.h>

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include <src/simulator.h>

namespace {

void SafeCall(NSimulator::i64 result, const char* operation) {
    if (result == -1) {
        throw std::runtime_error(std::string(operation) + " failed");
    }
}

}  // namespace

int main() {
    try {
        NSimulator::TSimulator sim(NVME_DEFAULT_CONFIG);

        constexpr int kSize = 8192;
        std::vector<char> data(kSize, 'x');
        std::vector<char> result(kSize);
        SafeCall(sim.PWrite(data.data(), kSize, 0), "pwrite");

        sleep(3);

        SafeCall(sim.PRead(result.data(), kSize, 0), "pread");
        sim.SyncTime();

        if (data != result) {
            std::cerr << "Read data differs from written data\n";
            return 1;
        }

        auto stats = sim.Stats();
        std::cout << "I/O time: " << stats.IoTime().count() << " ns\n"
                  << "User time: " << stats.UserTime().count() << " ns\n"
                  << "Model time: " << stats.TotalTime().count() << " ns\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
