#include <gtest/gtest.h>

#include <chrono>
#include <stdexcept>
#include <string>
#include <thread>

#include <src/core/event_loop/event_loop.h>
#include <src/utils/exception/exception.h>

namespace NSimulator::NTests {

using std::chrono_literals::operator""ms;
using std::chrono_literals::operator""ns;
using std::chrono_literals::operator""s;
using std::chrono_literals::operator""us;

namespace {

using TClock = std::chrono::steady_clock;

bool IsReady(corral::Shared<TOperation<TDuration>>& operation) {
    return operation.operator co_await().await_ready();
}

TOperation<TDuration> FinishAfter(TEventLoop& loop, TDuration delay) {
    co_await loop.Sleep(delay);
    co_return loop.Now();
}

TOperation<> FinishInTwoSteps(TEventLoop& loop) {
    co_await loop.Sleep(10ns);
    co_await loop.Sleep(5ns);
}

TOperation<> WaitImmediately(TEventLoop& loop) {
    loop.Wait(FinishAfter(loop, 20us));
    co_return;
}

}  // namespace

TEST(TimeSynchronizer, SkipsDeadlinesAtOrBeforeTheOrigin) {
    TTimeSynchronizer synchronizer(true);

    EXPECT_NO_THROW(synchronizer.WaitUntil(TDuration::min()));
    EXPECT_NO_THROW(synchronizer.WaitUntil(0ns));
}

TEST(TimeSynchronizer, WaitsForShortDeadlines) {
    TTimeSynchronizer synchronizer(true);
    const auto start = TClock::now();
    synchronizer.WaitUntil(50us);
    EXPECT_GE(TClock::now() - start, 50us);
}

TEST(EventLoop, VirtualTimeAdvancesWithoutWaiting) {
    TEventLoop loop;

    const auto start = TClock::now();
    EXPECT_EQ(loop.Wait(FinishAfter(loop, 1s)), 1s);
    EXPECT_LT(TClock::now() - start, 1s);
}

TEST(EventLoop, RealTimeStartsAtFirstScheduledEvent) {
    TEventLoop loop(TTimeSynchronizer(true));
    std::this_thread::sleep_for(2ms);

    const auto start = TClock::now();
    EXPECT_EQ(loop.Wait(FinishAfter(loop, 2ms)), 2ms);
    EXPECT_GE(TClock::now() - start, 2ms);
}

TEST(EventLoop, RealTimeIncludesTimeBetweenSchedulingAndWait) {
    TEventLoop loop(TTimeSynchronizer(true));
    const auto start = TClock::now();
    auto read = loop.Start(FinishAfter(loop, 50ms));
    std::this_thread::sleep_for(30ms);

    const auto beforeWait = TClock::now();
    EXPECT_EQ(loop.Wait(read), 50ms);
    const auto end = TClock::now();
    EXPECT_GE(end - start, 50ms);
    EXPECT_LT(end - beforeWait, 50ms);
}

TEST(EventLoop, RealTimeWaitsForEarlierEvents) {
    TEventLoop loop(TTimeSynchronizer(true));
    const auto start = TClock::now();
    auto handledAt = 0ns;
    loop.ScheduleAfter(1ms, [&] {
        handledAt = loop.Now();
        EXPECT_GE(TClock::now() - start, 1ms);
    });

    EXPECT_EQ(loop.Wait(FinishAfter(loop, 3ms)), 3ms);
    EXPECT_EQ(handledAt, 1ms);
    EXPECT_GE(TClock::now() - start, 3ms);
}

TEST(EventLoop, SlowHandlerDoesNotShiftLaterDeadlines) {
    TEventLoop loop(TTimeSynchronizer(true));
    TClock::time_point handlerEnd;
    auto handledAt = 0ns;
    loop.ScheduleAfter(1ms, [&] {
        std::this_thread::sleep_for(50ms);
        handlerEnd = TClock::now();
        loop.ScheduleAfter(40ms, [&] { handledAt = loop.Now(); });
    });

    loop.Wait(FinishAfter(loop, 42ms));
    ASSERT_EQ(handledAt, 41ms);
    EXPECT_LT(TClock::now() - handlerEnd, 40ms);
}

TEST(EventLoop, RealTimeRejectsClockOverflow) {
    TEventLoop loop(TTimeSynchronizer(true));

    EXPECT_THROW(loop.ScheduleAfter(TDuration::max(), [] {}), TException);
    EXPECT_EQ(loop.Now(), 0ns);
}

TEST(EventLoop, NestedEventUsesTheTimeOfItsParent) {
    TEventLoop loop;
    auto nestedTime = 0ns;
    loop.ScheduleAfter(20ns, [&] { loop.ScheduleAfter(5ns, [&] { nestedTime = loop.Now(); }); });

    loop.Wait(FinishAfter(loop, 30ns));
    EXPECT_EQ(nestedTime, 25ns);
}

TEST(EventLoop, ProcessesEventsAtTheirOwnTimesDuringUserWork) {
    TEventLoop loop;
    loop.AdvanceTime(50us);
    auto later = loop.Start(FinishAfter(loop, 31us));
    auto nested = 0ns;
    loop.ScheduleAfter(20us, [&] {
        EXPECT_EQ(loop.Now(), 70us);
        loop.ScheduleAfter(5us, [&] { nested = loop.Now(); });
    });
    auto boundary = loop.Start(FinishAfter(loop, 30us));

    loop.AdvanceTime(30us);
    EXPECT_EQ(nested, 75us);
    EXPECT_TRUE(IsReady(boundary));
    EXPECT_FALSE(IsReady(later));
    EXPECT_EQ(loop.Now(), 80us);
    EXPECT_EQ(loop.Wait(FinishAfter(loop, 50us)), 130us);
    EXPECT_EQ(loop.Wait(later), 81us);
}

TEST(EventLoop, AdvanceTimeChecksTheInterval) {
    TEventLoop loop;
    loop.AdvanceTime(1ns);
    EXPECT_THROW(loop.AdvanceTime(-1ns), TException);
    EXPECT_THROW(loop.AdvanceTime(TDuration::max()), TException);
    EXPECT_EQ(loop.Now(), 1ns);
}

TEST(EventLoop, WaitStopsWhenTheRequestedOperationCompletes) {
    TEventLoop loop;
    auto slow = loop.Start(FinishAfter(loop, 50ns));

    EXPECT_EQ(loop.Now(), 0ns);
    loop.Wait(FinishInTwoSteps(loop));
    EXPECT_EQ(loop.Now(), 15ns);
    EXPECT_FALSE(IsReady(slow));
    EXPECT_EQ(loop.Wait(slow), 50ns);
}

TEST(EventLoop, KeepsInsertionOrderAtTheSameTime) {
    TEventLoop loop;
    std::string order;
    loop.ScheduleAfter(1ns, [&] {
        order += 'A';
        loop.ScheduleAfter(0ns, [&] { order += 'C'; });
    });
    loop.ScheduleAfter(1ns, [&] { order += 'B'; });

    loop.Wait(FinishAfter(loop, 1ns));
    EXPECT_EQ(order, "AB");
    loop.Wait(FinishAfter(loop, 0ns));
    EXPECT_EQ(order, "ABC");
    EXPECT_EQ(loop.Now(), 1ns);
}

TEST(EventLoop, RejectsInvalidEvents) {
    TEventLoop loop;
    const auto action = [&] { EXPECT_EQ(loop.Now(), 1ns); };
    EXPECT_THROW(loop.ScheduleAfter(-1ns, action), TException);
    EXPECT_THROW(loop.ScheduleAfter(0ns, nullptr), TException);

    loop.ScheduleAfter(1ns, action);
    loop.Wait(FinishAfter(loop, 1ns));
    EXPECT_THROW(loop.ScheduleAfter(TDuration::max(), action), TException);
}

TEST(EventLoop, WaitPreservesEarlierResults) {
    TEventLoop loop;
    auto slow = loop.Start(FinishAfter(loop, 50ns));
    auto fast = loop.Start(FinishAfter(loop, 20ns));

    EXPECT_EQ(loop.Wait(slow), 50ns);
    EXPECT_EQ(loop.Wait(fast), 20ns);
    EXPECT_EQ(loop.Now(), 50ns);
}

TEST(EventLoop, AllOfOverlapsEqualDelays) {
    TEventLoop loop;
    auto [first, second] = loop.Wait(corral::allOf(FinishAfter(loop, 50us), FinishAfter(loop, 50us)));

    EXPECT_EQ(first, 50us);
    EXPECT_EQ(second, 50us);
    EXPECT_EQ(loop.Now(), 50us);
}

TEST(EventLoop, WaitingForOneOperationLeavesTheOtherRunning) {
    TEventLoop loop;
    auto slow = loop.Start(FinishAfter(loop, 50us));
    auto fast = loop.Start(FinishAfter(loop, 20us));

    EXPECT_EQ(loop.Wait(fast), 20us);
    EXPECT_EQ(loop.Now(), 20us);
    EXPECT_FALSE(IsReady(slow));
    loop.AdvanceTime(30us);
    EXPECT_TRUE(IsReady(slow));
    EXPECT_EQ(loop.Wait(slow), 50us);
    EXPECT_EQ(loop.Now(), 50us);
}

TEST(EventLoop, AnyOfKeepsStartedOperationsRunning) {
    TEventLoop loop;
    auto fast = loop.Start(FinishAfter(loop, 20us));
    auto slow = loop.Start(FinishAfter(loop, 50us));

    auto [first, second] = loop.Wait(corral::anyOf(fast, slow));
    ASSERT_TRUE(first);
    EXPECT_EQ(*first, 20us);
    EXPECT_FALSE(second);
    EXPECT_EQ(loop.Now(), 20us);
    EXPECT_EQ(loop.Wait(slow), 50us);
}

TEST(EventLoop, CancelledSleepLeavesNoEvent) {
    TEventLoop loop;
    auto [first, second] = loop.Wait(corral::anyOf(FinishAfter(loop, 20us), FinishAfter(loop, 50us)));
    EXPECT_EQ(first, 20us);
    EXPECT_FALSE(second);
    EXPECT_EQ(loop.Now(), 20us);

    corral::Event pending;
    EXPECT_THROW(loop.Wait(pending), TException);
    EXPECT_EQ(loop.Now(), 20us);
}

TEST(EventLoop, CancelsBackgroundSleepOnDestruction) {
    corral::Shared<TOperation<TDuration>> operation;
    {
        TEventLoop loop;
        operation = loop.Start(FinishAfter(loop, 50us));
        EXPECT_FALSE(operation.closed());
    }
    EXPECT_TRUE(operation.closed());
}

TEST(EventLoop, BackgroundErrorReachesWait) {
    TEventLoop loop;
    auto slow = loop.Start(FinishAfter(loop, 50us));
    auto failed = loop.Start(FinishAfter(loop, -1ns));

    EXPECT_THROW(loop.Wait(failed), TException);
    EXPECT_EQ(loop.Now(), 0ns);
    EXPECT_EQ(loop.Wait(slow), 50us);
}

TEST(EventLoop, CallbackErrorCancelsOnlyTheCurrentWait) {
    TEventLoop loop;
    auto other = loop.Start(FinishAfter(loop, 20us));
    loop.ScheduleAfter(10us, [] { throw std::logic_error("Callback failed"); });

    EXPECT_THROW(loop.Wait(FinishAfter(loop, 20us)), std::logic_error);
    EXPECT_EQ(loop.Now(), 10us);
    EXPECT_EQ(loop.Wait(other), 20us);
}

TEST(EventLoop, RejectsNestedWait) {
    TEventLoop loop;
    EXPECT_THROW(loop.Wait(WaitImmediately(loop)), TException);
    EXPECT_EQ(loop.Now(), 0ns);

    loop.ScheduleAfter(10us, [&] { loop.Wait(FinishAfter(loop, 20us)); });

    EXPECT_THROW(loop.Wait(FinishAfter(loop, 50us)), TException);
    EXPECT_EQ(loop.Now(), 10us);
    EXPECT_EQ(loop.Wait(FinishAfter(loop, 5us)), 15us);
}

TEST(EventLoop, ZeroDelayYieldsToEarlierEvents) {
    TEventLoop loop;
    auto first = loop.Start(FinishAfter(loop, 0ns));
    auto second = loop.Start(FinishAfter(loop, 0ns));

    EXPECT_EQ(loop.Wait(first), 0ns);
    EXPECT_FALSE(IsReady(second));
    EXPECT_EQ(loop.Wait(second), 0ns);
    EXPECT_EQ(loop.Now(), 0ns);
}

TEST(EventLoop, RejectsNegativeDelay) {
    TEventLoop loop;
    EXPECT_THROW(loop.Wait(FinishAfter(loop, -1ns)), TException);
}

TEST(EventLoop, WaitFailsWhenNoEventCanCompleteTheOperation) {
    TEventLoop loop;
    TEventLoop other;
    auto operation = other.Start(FinishAfter(other, 1ns));

    EXPECT_THROW(loop.Wait(operation), TException);
    EXPECT_EQ(other.Wait(operation), 1ns);
}

}  // namespace NSimulator::NTests
