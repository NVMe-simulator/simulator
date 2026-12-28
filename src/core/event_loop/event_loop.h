#pragma once

#include <corral/corral.h>

#include <coroutine>
#include <exception>
#include <functional>
#include <map>
#include <type_traits>
#include <utility>

#include "time_synchronizer.h"
#include <src/utils/generic/non_copyable.h>
#include <src/utils/macro/macro.h>

namespace NSimulator {

using TAction = std::move_only_function<void() &&>;

template <typename T = void>
using TOperation = corral::Task<T>;

class TEventLoop : private TNonCopyable {
    using TEvents = std::multimap<TDuration, TAction>;

public:
    struct TSleep : std::suspend_always {
        TEventLoop& Loop;
        TDuration Duration;
        TEvents::iterator Event;

        void await_suspend(corral::Handle next);               // NOLINT(readability-identifier-naming)
        std::true_type await_cancel(corral::Handle) noexcept;  // NOLINT(readability-identifier-naming)
    };

    explicit TEventLoop(TTimeSynchronizer synchronizer = TTimeSynchronizer());

    TDuration Now() const;
    void StartRealClock();
    TDuration ElapsedRealTime() const;
    void ScheduleAfter(TDuration delay, TAction action);
    void AdvanceTime(TDuration duration);
    [[nodiscard]] TSleep Sleep(TDuration duration);

    template <typename T>
    [[nodiscard]] auto Start(TOperation<T> operation) {
        corral::Shared shared(std::move(operation));
        Background_.start(RunInBackground<T>, shared);
        return shared;
    }

    template <corral::Awaitable T>
    auto Wait(T&& operation) {
        ENSURE(!Running_ && OnError_.empty(), "Wait is already active on this loop");

        auto [failed, result] = corral::run(*this, corral::anyOf(OnError_.park(), std::forward<T>(operation)));
        if (failed) {
            std::rethrow_exception(std::exchange(Error_, nullptr));
        }
        return std::move(result).value();
    }

private:
    friend struct corral::EventLoopTraits<TEventLoop>;

    template <typename T>
    static TOperation<> RunInBackground(corral::Shared<TOperation<T>> operation) {
        try {
            co_await operation;
        } catch (...) {
        }
    }

    void SetTime(TDuration time);
    void Run();
    void RunNext();

    TTimeSynchronizer Synchronizer_;
    TDuration Now_ = TDuration::zero();
    TEvents Events_;
    bool Running_ = false;
    corral::ParkingLot OnError_;
    std::exception_ptr Error_;

    corral::UnsafeNursery Background_;
};

}  // namespace NSimulator

template <>
struct corral::EventLoopTraits<NSimulator::TEventLoop> {
    using TLoop = NSimulator::TEventLoop;

    static corral::EventLoopID eventLoopID(TLoop& loop) noexcept {  // NOLINT(readability-identifier-naming)
        return corral::EventLoopID(&loop);
    }

    static bool isRunning(TLoop& loop) noexcept {  // NOLINT(readability-identifier-naming)
        return loop.Running_;
    }

    static void run(TLoop& loop) {  // NOLINT(readability-identifier-naming)
        loop.Run();
    }

    static void stop(TLoop& loop) noexcept {  // NOLINT(readability-identifier-naming)
        loop.Running_ = false;
    }
};
