#pragma once

#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>

#include <src/utils/generic/non_copyable.h>

namespace NSimulator {

enum class ELatencyType : int8_t {
    PcieTransfer,

    NandRead,
    NandProgram,
    NandErase
};

namespace NStats {

std::chrono::nanoseconds StringToNano(std::string_view str);
void BusySleep(std::chrono::nanoseconds);

struct TLatencyConfig {
    bool NoSleep;

    std::chrono::nanoseconds PcieTransfer;

    std::chrono::nanoseconds NandRead;
    std::chrono::nanoseconds NandProgram;
    std::chrono::nanoseconds NandErase;
};

class TLatencyManager {
public:
    class TDeferredWait : private TNonCopyable {
    public:
        ~TDeferredWait();

        void AddLatency(ELatencyType type);

    private:
        friend class TLatencyManager;
        explicit TDeferredWait(TLatencyManager& manager);

        TLatencyManager& Manager_;
        std::chrono::steady_clock::time_point Deadline_{};
    };

    TLatencyManager() = default;

    static TLatencyManager& Instance();

    void SetUp(const std::string& configPath);

    bool IsRealTime() const;
    std::chrono::nanoseconds GetLatency(ELatencyType);

    void Wait(ELatencyType);
    void WaitForEach(ELatencyType, uint64_t);
    TDeferredWait WaitOnScopeExit() &;

    void StartTimekeeping();
    std::chrono::steady_clock::time_point SimulationTime() const;
    std::chrono::steady_clock::duration CurrentRunDuration() const;

private:
    void Wait(std::chrono::nanoseconds);

    TLatencyConfig Config_{};
    bool IsConfigured_ = false;

    std::chrono::nanoseconds VirtualTimeOffset_{};
    std::chrono::steady_clock::time_point RunStart_;
};

}  // namespace NStats

}  // namespace NSimulator
