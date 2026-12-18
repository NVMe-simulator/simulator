#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

using namespace std::chrono_literals;

// #define NoSleepMode 0

namespace NSimulator {

enum class ELatencyType : int8_t {
    kPcieTransfer,

    kNandRead,
    kNandProgram,
    kNandErase
};

namespace NStats {

std::chrono::nanoseconds StringToNano(std::string_view str);


struct TLatencyConfig {
    std::chrono::nanoseconds pcie_transfer;

    std::chrono::nanoseconds nand_read;
    std::chrono::nanoseconds nand_program;
    std::chrono::nanoseconds nand_erase;
};

class TLatencyManager {
public:
    static TLatencyManager& Instance();

    void SetUp(const std::string& cfg_path);

    std::chrono::nanoseconds GetLatency(ELatencyType);

    void Wait(ELatencyType);
    void WaitForEach(ELatencyType, uint64_t);

    void StartTimekeeping();
    std::chrono::steady_clock::duration CurrentRunDuration() const;

private:
    TLatencyManager() = default;

    void Wait(std::chrono::nanoseconds);

    TLatencyConfig cfg_;

#ifdef NoSleepMode
    std::chrono::nanoseconds total_ = 0ns;
#endif

    bool setted_up_ = false;

    std::chrono::steady_clock::time_point start_;
};

} // namespace NStats

} // namespace NSimulator
