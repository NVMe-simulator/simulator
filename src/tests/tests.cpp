#include <gtest/gtest.h>

#include <cerrno>
#include <chrono>
#include <limits>
#include <string>
#include <thread>

#include <src/core/interface/pcie/transfer.h>
#include <src/core/nvme/nand/device.h>
#include <src/simulator.h>
#include <src/utils/exception/exception.h>

namespace NSimulator::NTests {

using std::chrono_literals::operator""ms;
using std::chrono_literals::operator""ns;
using std::chrono_literals::operator""s;
using std::chrono_literals::operator""us;

TEST(Simulator, CountsEachTransferAndPageOnce) {
    TConfig config;
    config.Latencies.NandRead = 50us;
    config.Latencies.NandProgram = 200us;
    TSimulator sim(config);
    std::string buf(8192, 'x');

    EXPECT_EQ(sim.Stats().TotalTime(), 0ns);
    EXPECT_EQ(sim.PRead(buf.data(), 4096, 8192), 4096);
    auto afterRead = sim.Stats();
    auto readTime = sim.Now();
    EXPECT_EQ(sim.PWrite(buf.data(), buf.size(), 8192), 8192);
    auto stats = sim.Stats();
    EXPECT_EQ(afterRead.TotalTime(), readTime);
    EXPECT_EQ(afterRead.IoTime(), 50us + 64ns + 4096ns + 16ns);
    EXPECT_EQ(stats.IoTime() - afterRead.IoTime(), 2 * 200us + 64ns + 8192ns + 16ns);
    EXPECT_EQ(stats.TotalTime(), stats.IoTime() + stats.UserTime());
    EXPECT_EQ(stats.TotalTime(), sim.Now());
}

TEST(Simulator, SyncIncludesWorkBeforeAndAfterIo) {
    TConfig config;
    config.RealTime = true;
    TStats saved;
    {
        TSimulator sim(config);
        std::this_thread::sleep_for(2ms);
        char byte;
        sim.PRead(&byte, 1, 0);
        auto before = sim.Stats();
        EXPECT_GE(before.UserTime(), 2ms);
        std::this_thread::sleep_for(2ms);
        sim.SyncTime();
        saved = sim.Stats();
        EXPECT_GE(saved.UserTime() - before.UserTime(), 2ms);
        EXPECT_EQ(saved.IoTime(), before.IoTime());
        EXPECT_EQ(sim.Now(), saved.TotalTime());
    }
    EXPECT_GE(saved.TotalTime(), saved.IoTime() + saved.UserTime());
}

TEST(Simulator, SyncBetweenUserCalculations) {
    TConfig config;
    config.RealTime = true;
    TSimulator sim(config);
    std::this_thread::sleep_for(2ms);
    sim.SyncTime();
    auto first = sim.Stats();
    EXPECT_GE(first.UserTime(), 2ms);

    std::this_thread::sleep_for(2ms);
    sim.SyncTime();
    auto second = sim.Stats();
    EXPECT_GE(second.UserTime() - first.UserTime(), 2ms);
    EXPECT_EQ(second.IoTime(), 0ns);
    EXPECT_GE(second.TotalTime(), second.UserTime());

    std::this_thread::sleep_for(2ms);
    ASSERT_EQ(sim.PWrite("x", 1, 0), 1);
    EXPECT_GE(sim.Stats().UserTime() - second.UserTime(), 2ms);
    EXPECT_EQ(sim.Stats().IoTime(), 4176ns);
}

TEST(Simulator, DisablingStatsKeepsTheModelRunning) {
    TConfig config;
    config.CollectStats = false;
    config.Latencies.NandProgram = 1s;
    TSimulator sim(config);
    char byte;
    ASSERT_EQ(sim.PWrite("x", 1, 0), 1);
    ASSERT_EQ(sim.PRead(&byte, 1, 0), 1);
    sim.SyncTime();
    EXPECT_EQ(byte, 'x');
    EXPECT_GE(sim.Now(), 1s);
    auto stats = sim.Stats();
    EXPECT_EQ(stats.IoTime(), 0ns);
    EXPECT_EQ(stats.UserTime(), 0ns);
    EXPECT_EQ(stats.TotalTime(), 0ns);
}

TEST(Simulator, UsesExplicitByteOffsets) {
    TConfig config;
    TSimulator sim(config);
    std::string buf(6, 'x');

    ASSERT_EQ(sim.PWrite("def", 3, 3), 3);
    ASSERT_EQ(sim.PWrite("abc", 3, 0), 3);
    ASSERT_EQ(sim.PRead(buf.data(), buf.size(), 0), 6);
    EXPECT_EQ(buf, "abcdef");

    ASSERT_EQ(sim.PRead(buf.data(), 2, 3), 2);
    EXPECT_EQ(buf.substr(0, 2), "de");
    ASSERT_EQ(sim.PWrite("!", 1, 5), 1);
    ASSERT_EQ(sim.PRead(buf.data(), buf.size(), 0), 6);
    EXPECT_EQ(buf, "abcde!");
}

TEST(Simulator, PartialWritePreservesBothPages) {
    TConfig config;
    config.Latencies.NandRead = 10ns;
    config.Latencies.NandProgram = 100ns;
    TSimulator sim(config);
    std::string data(8192, 'a');
    ASSERT_EQ(sim.PWrite(data.data(), data.size(), 0), 8192);

    auto start = sim.Stats().IoTime();
    ASSERT_EQ(sim.PWrite("0123456789abcdef", 16, 4090), 16);
    EXPECT_EQ(sim.Stats().IoTime() - start, 200ns + 64ns + 8192ns + 16ns);

    data.replace(4090, 16, "0123456789abcdef");
    std::string result(8192, 'x');
    ASSERT_EQ(sim.PRead(result.data(), result.size(), 0), 8192);
    EXPECT_EQ(result, data);
}

TEST(Simulator, UnwrittenBytesAreZero) {
    TConfig config;
    config.Ssd = {8, 8};
    config.Latencies.NandRead = 50ns;
    TSimulator sim(config);

    constexpr i64 kOffset = 1LL << 40;
    ASSERT_EQ(sim.PWrite("ab", 2, kOffset + 9), 2);
    auto start = sim.Stats().IoTime();
    std::string buf(24, 'x');
    ASSERT_EQ(sim.PRead(buf.data(), buf.size(), kOffset), 24);
    EXPECT_EQ(sim.Stats().IoTime() - start, 64ns + 3 * 50ns + 24ns + 16ns);
    std::string expected(24, '\0');
    expected.replace(9, 2, "ab");
    EXPECT_EQ(buf, expected);
}

TEST(Simulator, EmptyAndInvalidRangesDoNotReachTheSsd) {
    TConfig config;
    TSimulator sim(config);
    char byte;

    auto savedErrno = errno;
    EXPECT_EQ(sim.PRead(nullptr, 0, 0), 0);
    EXPECT_EQ(sim.PWrite(nullptr, 0, 100), 0);
    EXPECT_EQ(sim.PRead(&byte, 1, -1), -1);
    EXPECT_EQ(sim.PWrite("ab", 2, std::numeric_limits<i64>::max()), -1);
    EXPECT_EQ(sim.PRead(nullptr, 1, 0), -1);
    EXPECT_EQ(sim.PWrite(nullptr, 1, 0), -1);
    EXPECT_EQ(errno, savedErrno);
    EXPECT_EQ(sim.Now(), 0ns);
}

TEST(Simulator, FailedIoPreservesDataAndBuffer) {
    TConfig config;
    config.Ssd = {1, 1};
    TSimulator sim(config);
    ASSERT_EQ(sim.PWrite("a", 1, 0), 1);

    auto start = sim.Stats().IoTime();
    std::string data(65537, 'x');
    auto savedErrno = errno;
    EXPECT_EQ(sim.PWrite(data.data(), data.size(), 0), -1);
    EXPECT_EQ(errno, savedErrno);
    EXPECT_EQ(sim.Stats().IoTime() - start, 64ns + 16ns);

    EXPECT_EQ(sim.PRead(data.data(), data.size(), 0), -1);
    EXPECT_EQ(errno, savedErrno);
    EXPECT_EQ(data, std::string(65537, 'x'));

    char byte;
    ASSERT_EQ(sim.PRead(&byte, 1, 0), 1);
    EXPECT_EQ(byte, 'a');
}

TEST(Simulator, RejectsInvalidPageSizes) {
    TConfig config;
    config.Ssd = {0, 0};
    EXPECT_THROW(TSimulator sim(config), TException);
    config.Ssd = {512, 4096};
    EXPECT_THROW(TSimulator sim(config), TException);
}

TEST(Simulator, SimulatorsHaveIndependentClocksAndSettings) {
    TConfig config;
    config.Latencies.NandRead = 1s;
    TSimulator first(config);
    config.Latencies.NandRead = 5ns;
    TSimulator second(config);
    char byte;

    auto start = std::chrono::steady_clock::now();
    first.PRead(&byte, 1, 0);
    EXPECT_LT(std::chrono::steady_clock::now() - start, 1s);
    auto firstTime = first.Now();
    EXPECT_EQ(first.Stats().IoTime(), 1s + 4176ns);
    EXPECT_EQ(second.Now(), 0ns);
    second.PRead(&byte, 1, 0);
    EXPECT_EQ(second.Stats().IoTime(), 5ns + 4176ns);
    EXPECT_EQ(first.Now(), firstTime);
}

TEST(Simulator, VirtualModeCountsCpuWorkBetweenCalls) {
    TConfig config;
    config.Latencies.NandRead = 1s;
    TSimulator sim(config);
    char byte;

    sim.PRead(&byte, 1, 0);
    auto before = sim.Stats();
    auto start = std::chrono::steady_clock::now();
    std::this_thread::sleep_for(20ms);
    auto workStart = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - workStart < 1ms) {
    }
    sim.SyncTime();
    auto synced = sim.Stats();
    EXPECT_GT(synced.UserTime(), before.UserTime());
    EXPECT_EQ(synced.IoTime(), before.IoTime());
    EXPECT_EQ(sim.Now(), synced.IoTime() + synced.UserTime());
    sim.PRead(&byte, 1, 0);
    auto stats = sim.Stats();
    EXPECT_LT(stats.UserTime(), std::chrono::steady_clock::now() - start - 10ms);
    EXPECT_EQ(stats.IoTime(), 2s + 2 * 4176ns);
    EXPECT_EQ(stats.TotalTime(), stats.IoTime() + stats.UserTime());
}

TEST(Simulator, RealTimeIncludesTheGapWithoutWaitingTwice) {
    TConfig config;
    config.RealTime = true;
    config.Latencies.NandRead = 2ms;
    TSimulator sim(config);
    char byte;

    auto start = std::chrono::steady_clock::now();
    sim.PRead(&byte, 1, 0);
    EXPECT_GE(std::chrono::steady_clock::now() - start, 2ms);
    EXPECT_EQ(sim.Stats().IoTime(), 2ms + 4176ns);

    std::this_thread::sleep_for(30ms);
    auto beforeRead = std::chrono::steady_clock::now();
    sim.PRead(&byte, 1, 0);
    auto elapsed = std::chrono::steady_clock::now() - beforeRead;
    EXPECT_GE(elapsed, 2ms);
    EXPECT_LT(elapsed, 30ms);
    auto stats = sim.Stats();
    EXPECT_GE(stats.UserTime(), 30ms);
    EXPECT_EQ(stats.IoTime(), 4ms + 2 * 4176ns);
    EXPECT_GE(stats.TotalTime(), stats.IoTime() + stats.UserTime());
}

TEST(Simulator, IndependentOperationsOverlapOnOneLoop) {
    TEventLoop loop;
    TConfig config;
    config.Latencies.PcieBytesPerSecond = 4'000'000'000;
    config.Latencies.NandErase = 2ms;
    TSimulationContext context{loop, config};
    TNandDevice nand(context);
    TPcieTransfer pcie(context);

    auto erase = loop.Start(nand.Erase(TBlockAddr{0}));
    loop.Wait(pcie.Transfer(EDirection::ToHost, 4097));
    EXPECT_EQ(loop.Now(), 1025ns);
    EXPECT_FALSE(erase.operator co_await().await_ready());
    loop.Wait(erase);
    EXPECT_EQ(loop.Now(), 2ms);
}

TEST(Simulator, RejectsTransferTimeOverflow) {
    TEventLoop loop;
    TConfig config;
    config.Latencies.PcieBytesPerSecond = 1;
    TPcieTransfer pcie({loop, config});
    EXPECT_THROW(loop.Wait(pcie.Transfer(EDirection::ToHost, std::numeric_limits<usize>::max())), TException);
    EXPECT_EQ(loop.Now(), 0ns);
}

TEST(Simulator, CountsTimeUntilModelError) {
    TConfig config;
    config.Latencies.NandRead = TDuration::max();
    TSimulator sim(config);
    char byte;

    EXPECT_THROW(sim.PRead(&byte, 1, 0), TException);
    EXPECT_EQ(sim.Stats().IoTime(), 64ns);
}

}  // namespace NSimulator::NTests
