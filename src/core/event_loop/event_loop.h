#pragma once

#include <boost/cobalt/promise.hpp>
#include <coroutine>
#include <functional>
#include <map>

#include "time_synchronizer.h"
#include <src/utils/generic/non_copyable.h>

namespace NSimulator {

using TAction = std::move_only_function<void() &&>;

template <typename T = void>
using TOperation = boost::cobalt::promise<T>;

class TEventLoop : private TNonCopyable {
public:
    struct TSleep : std::suspend_always {
        TEventLoop& Loop;
        TDuration Duration;

        void await_suspend(std::coroutine_handle<> next) const;  // NOLINT(readability-identifier-naming)
    };

    explicit TEventLoop(TTimeSynchronizer synchronizer = TTimeSynchronizer());

    TDuration Now() const;
    void ScheduleAfter(TDuration delay, TAction action);
    [[nodiscard]] TSleep Sleep(TDuration duration);

    template <typename TPromise>
    auto Wait(TPromise&& operation) {
        while (!operation.ready()) {
            RunNext();
        }
        return operation.get();
    }

private:
    void SetTime(TDuration time);
    void RunNext();

    TTimeSynchronizer Synchronizer_;
    TDuration Now_ = TDuration::zero();
    std::multimap<TDuration, TAction> Events_;
};

}  // namespace NSimulator
