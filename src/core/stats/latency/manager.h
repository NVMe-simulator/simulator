#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>

namespace NSimulator {

enum class ELatencyType : int8_t {
    PcieTransfer,

    NandRead,
    NandProgram,
    NandErase
};

namespace NStats {

std::chrono::nanoseconds StringToNano(std::string_view str);

struct TLatencyConfig {
    std::chrono::nanoseconds PcieTransfer;

    std::chrono::nanoseconds NandRead;
    std::chrono::nanoseconds NandProgram;
    std::chrono::nanoseconds NandErase;
};

class TLatencyManager {
public:
    static TLatencyManager& Instance();

    void SetUp(const std::string& configPath);

    std::chrono::nanoseconds GetLatency(ELatencyType);

    void Wait(ELatencyType);
    void WaitForEach(ELatencyType, uint64_t);

    void StartTimekeeping();
    std::chrono::steady_clock::duration CurrentRunDuration() const;

private:
    TLatencyManager() = default;

    void Wait(std::chrono::nanoseconds);

    TLatencyConfig Config_{};

#ifdef NoSleepMode
    std::chrono::nanoseconds Total_{};
#endif

    bool IsConfigured_ = false;

    std::chrono::steady_clock::time_point Start_;
};

}  // namespace NStats

}  // namespace NSimulator
