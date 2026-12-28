#include "event_loop.h"

#include <exception>
#include <utility>

#include <src/utils/macro/macro.h>

namespace NSimulator {

TEventLoop::TEventLoop(TTimeSynchronizer synchronizer) : Synchronizer_(synchronizer), Background_(*this) {
}

void TEventLoop::TSleep::await_suspend(corral::Handle next) {
    auto time = Loop.Synchronizer_.Deadline(Loop.Now_, Duration);
    Event = Loop.Events_.emplace(time, next);
}

std::true_type TEventLoop::TSleep::await_cancel(corral::Handle) noexcept {
    Loop.Events_.erase(Event);
    return {};
}

TDuration TEventLoop::Now() const {
    return Now_;
}

void TEventLoop::StartRealClock() {
    Synchronizer_.StartClock();
}

TDuration TEventLoop::ElapsedRealTime() const {
    return Synchronizer_.Elapsed();
}

void TEventLoop::ScheduleAfter(TDuration delay, TAction action) {
    ENSURE(action, "Event has no action");
    Events_.emplace(Synchronizer_.Deadline(Now_, delay), std::move(action));
}

void TEventLoop::AdvanceTime(TDuration duration) {
    auto target = Synchronizer_.Deadline(Now_, duration);
    while (!Events_.empty() && Events_.begin()->first <= target) {
        RunNext();
    }
    SetTime(target);
}

void TEventLoop::SetTime(TDuration time) {
    if (time <= Now_) {
        return;
    }
    Synchronizer_.WaitUntil(time);
    Now_ = time;
}

TEventLoop::TSleep TEventLoop::Sleep(TDuration duration) {
    return {std::suspend_always(), *this, duration, {}};
}

void TEventLoop::Run() {
    Running_ = true;
    while (Running_) {
        try {
            RunNext();
        } catch (...) {
            if (OnError_.empty()) {
                Running_ = false;
                throw;
            }
            Error_ = std::current_exception();
            OnError_.unparkOne();
        }
    }
}

void TEventLoop::RunNext() {
    ENSURE(!Events_.empty(), "No events left to finish the operation");

    auto [time, action] = std::move(*Events_.begin());
    Events_.erase(Events_.begin());
    SetTime(time);
    std::move(action)();
}

}  // namespace NSimulator
