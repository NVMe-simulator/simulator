#pragma once

#include <chrono>
#include <optional>

#include <src/core/types.h>

namespace NSimulator {

class TTimeSynchronizer {
public:
    explicit TTimeSynchronizer(bool realTime = false);

    void StartClock();
    TDuration Elapsed() const;
    TDuration Deadline(TDuration now, TDuration delay);
    void WaitUntil(TDuration time);

private:
    using TClock = std::chrono::steady_clock;

    void CheckDeadline(TDuration time);

    bool RealTime_;
    std::optional<TClock::time_point> Start_;
};

}  // namespace NSimulator
