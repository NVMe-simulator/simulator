#include "event_loop.h"

#include <boost/asio/io_context.hpp>
#include <boost/cobalt/this_thread.hpp>
#include <boost/cobalt/unique_handle.hpp>
#include <tuple>
#include <utility>

#include <src/utils/macro/macro.h>

namespace NSimulator {

TEventLoop::TEventLoop(TTimeSynchronizer synchronizer) : Synchronizer_(synchronizer) {
    if (!boost::cobalt::this_thread::has_executor()) {
        thread_local boost::asio::io_context context;
        boost::cobalt::this_thread::set_executor(context.get_executor());
    }
}

void TEventLoop::TSleep::await_suspend(std::coroutine_handle<> next) const {
    using TContinuation = boost::cobalt::unique_handle<void>;
    const auto time = Loop.Synchronizer_.Deadline(Loop.Now_, Duration);
    Loop.Events_.emplace(std::piecewise_construct, std::forward_as_tuple(time),
                         std::forward_as_tuple(std::in_place_type<TContinuation>, next.address()));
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
    return {std::suspend_always(), *this, duration};
}

void TEventLoop::RunNext() {
    ENSURE(!Events_.empty(), "No events left to finish the operation");

    auto [time, action] = std::move(*Events_.begin());
    Events_.erase(Events_.begin());
    SetTime(time);
    std::move(action)();
}

}  // namespace NSimulator
