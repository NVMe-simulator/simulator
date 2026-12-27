#pragma once

#include <chrono>
#include <optional>

namespace NSimulator {

using TDuration = std::chrono::nanoseconds;

class TTimeSynchronizer {
public:
    explicit TTimeSynchronizer(bool realTime = false);

    TDuration Deadline(TDuration now, TDuration delay);
    void WaitUntil(TDuration time);

private:
    using TClock = std::chrono::steady_clock;

    void CheckDeadline(TDuration time);

    bool RealTime_;
    std::optional<TClock::time_point> Start_;
};

}  // namespace NSimulator
