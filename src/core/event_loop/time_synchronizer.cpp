#include "time_synchronizer.h"

#include <thread>

#include <src/utils/macro/macro.h>

namespace NSimulator {

namespace {

// TODO(?): Needs more experiments.
constexpr auto kSpinTime = std::chrono::microseconds(100);

}  // namespace

TTimeSynchronizer::TTimeSynchronizer(bool realTime) : RealTime_(realTime) {
}

void TTimeSynchronizer::StartClock() {
    if (RealTime_ && !Start_) {
        Start_ = TClock::now();
    }
}

TDuration TTimeSynchronizer::Elapsed() const {
    if (!Start_) {
        return TDuration::zero();
    }
    return std::chrono::duration_cast<TDuration>(TClock::now() - *Start_);
}

void TTimeSynchronizer::CheckDeadline(TDuration time) {
    StartClock();
    ENSURE(time <= TClock::time_point::max() - *Start_, "Deadline is too far in the future");
}

TDuration TTimeSynchronizer::Deadline(TDuration now, TDuration delay) {
    ENSURE(delay >= TDuration::zero(), "Delay cannot be negative");
    ENSURE(now <= TDuration::max() - delay, "Event time is too large");
    const auto time = now + delay;
    if (RealTime_) {
        CheckDeadline(time);
    }
    return time;
}

void TTimeSynchronizer::WaitUntil(TDuration time) {
    if (!RealTime_ || time <= TDuration::zero()) {
        return;
    }

    CheckDeadline(time);
    const auto deadline = *Start_ + time;
    if (deadline - TClock::now() > kSpinTime) {
        std::this_thread::sleep_until(deadline - kSpinTime);
    }
    while (TClock::now() < deadline) {
    }
}

}  // namespace NSimulator
