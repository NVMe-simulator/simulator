#include <gtest/gtest.h>
#include <test_config.h>

#include <chrono>
#include <stdexcept>
#include <string_view>
#include <toml++/toml.hpp>

#include <src/core/stats/latency/manager.h>

namespace NSimulator::NStats::NTests {
namespace {

class TLatencyManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        SleepManager.SetUp(kConfigPath);
        NoSleepManager.SetUp(kNoSleepConfigPath);
    }

    void ExpectNoSleepDuration(std::chrono::steady_clock::time_point before, std::chrono::nanoseconds expected) {
        const auto elapsed = NoSleepManager.CurrentRunDuration();
        const auto wallTime = std::chrono::steady_clock::now() - before;
        EXPECT_GE(elapsed, expected);
        EXPECT_LE(elapsed, expected + wallTime);
    }

    TLatencyManager SleepManager;
    TLatencyManager NoSleepManager;
};

}  // namespace

TEST(LatencyManagerUtils, StringToNano) {
    EXPECT_EQ(StringToNano("67ns"), std::chrono::nanoseconds{67});
    EXPECT_EQ(StringToNano("67us"), std::chrono::nanoseconds{67'000});
    EXPECT_EQ(StringToNano("67ms"), std::chrono::nanoseconds{67'000'000});
    EXPECT_EQ(StringToNano("67s"), std::chrono::nanoseconds{67'000'000'000});
}

TEST(LatencyManagerUtils, BadStringToNanoFailed) {
    EXPECT_THROW(StringToNano("ns"), std::invalid_argument);
    EXPECT_THROW(StringToNano(".0ns"), std::invalid_argument);
    EXPECT_THROW(StringToNano(".ns"), std::invalid_argument);
    EXPECT_THROW(StringToNano("fkfkkfkfkfns"), std::invalid_argument);
    EXPECT_THROW(StringToNano("fkfkkfkfkf"), std::invalid_argument);
    EXPECT_THROW(StringToNano("100000000000s"), std::overflow_error);
}

TEST(LatencyManagerUtils, BusySleepShortDelays) {
    constexpr auto kDelay = std::chrono::nanoseconds{50};
    constexpr int kRepeats = 10'000;
    BusySleep(std::chrono::nanoseconds{1});

    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < kRepeats; ++i) {
        BusySleep(kDelay);
    }
    const auto elapsed = std::chrono::steady_clock::now() - start;
    EXPECT_GE(elapsed, kDelay * kRepeats / 2);
}

TEST(LatencyManager, ReturnsSameInstance) {
    EXPECT_EQ(&TLatencyManager::Instance(), &TLatencyManager::Instance());
}

TEST(LatencyConfig, ReadsPcieTransfer) {
    const auto config = toml::parse_file(kConfigPath);
    const auto delay = config["pcie_transfer"].value<std::string_view>();
    ASSERT_TRUE(delay.has_value());
    EXPECT_EQ(*delay, "1ms");
}

TEST_F(TLatencyManagerTest, LoadsAllLatencies) {
    for (auto* manager : {&SleepManager, &NoSleepManager}) {
        EXPECT_EQ(manager->GetLatency(ELatencyType::PcieTransfer), std::chrono::milliseconds{1});
        EXPECT_EQ(manager->GetLatency(ELatencyType::NandRead), std::chrono::milliseconds{2});
        EXPECT_EQ(manager->GetLatency(ELatencyType::NandProgram), std::chrono::milliseconds{3});
        EXPECT_EQ(manager->GetLatency(ELatencyType::NandErase), std::chrono::milliseconds{4});
    }
}

TEST_F(TLatencyManagerTest, WaitAddsLatencyWithoutSleeping) {
    const auto before = std::chrono::steady_clock::now();
    NoSleepManager.StartTimekeeping();
    NoSleepManager.WaitForEach(ELatencyType::PcieTransfer, 1000);
    const auto elapsed = NoSleepManager.CurrentRunDuration();
    const auto wallTime = std::chrono::steady_clock::now() - before;

    EXPECT_LT(wallTime, std::chrono::seconds{1});
    EXPECT_GE(elapsed, std::chrono::seconds{1});
    EXPECT_LE(elapsed, wallTime + std::chrono::seconds{1});
}

TEST_F(TLatencyManagerTest, WaitSleepsForConfiguredLatency) {
    constexpr int kTransfers = 4;
    const auto expected = SleepManager.GetLatency(ELatencyType::PcieTransfer) * kTransfers;
    const auto before = std::chrono::steady_clock::now();
    SleepManager.StartTimekeeping();
    SleepManager.WaitForEach(ELatencyType::PcieTransfer, kTransfers);
    const auto elapsed = SleepManager.CurrentRunDuration();
    const auto wallTime = std::chrono::steady_clock::now() - before;

    EXPECT_GE(elapsed, expected);
    EXPECT_LE(elapsed, wallTime);
}

TEST_F(TLatencyManagerTest, DeferredWaitAccumulatesSequentialLatencies) {
    const auto before = std::chrono::steady_clock::now();
    NoSleepManager.StartTimekeeping();
    {
        auto wait = NoSleepManager.WaitOnScopeExit();
        wait.AddLatency(ELatencyType::NandRead);
        wait.AddLatency(ELatencyType::NandProgram);
        ExpectNoSleepDuration(before, std::chrono::milliseconds{0});
    }
    ExpectNoSleepDuration(before, std::chrono::milliseconds{5});
}

TEST_F(TLatencyManagerTest, IndependentWaitsOverlapInEitherDestructionOrder) {
    for (bool longerFirst : {true, false}) {
        const auto before = std::chrono::steady_clock::now();
        NoSleepManager.StartTimekeeping();
        {
            auto first = NoSleepManager.WaitOnScopeExit();
            auto second = NoSleepManager.WaitOnScopeExit();
            first.AddLatency(longerFirst ? ELatencyType::NandErase : ELatencyType::NandRead);
            second.AddLatency(longerFirst ? ELatencyType::NandRead : ELatencyType::NandErase);
        }
        ExpectNoSleepDuration(before, std::chrono::milliseconds{4});
    }
}

TEST_F(TLatencyManagerTest, DeferredWaitAccountsForElapsedTime) {
    const auto before = std::chrono::steady_clock::now();
    NoSleepManager.StartTimekeeping();
    {
        auto wait = NoSleepManager.WaitOnScopeExit();
        wait.AddLatency(ELatencyType::NandRead);
        NoSleepManager.Wait(ELatencyType::NandProgram);
        wait.AddLatency(ELatencyType::NandErase);
        NoSleepManager.Wait(ELatencyType::NandRead);
    }
    ExpectNoSleepDuration(before, std::chrono::milliseconds{7});
}

TEST_F(TLatencyManagerTest, NoSleepDeadlineIncludesRealAndVirtualTime) {
    const auto before = std::chrono::steady_clock::now();
    NoSleepManager.StartTimekeeping();
    {
        auto wait = NoSleepManager.WaitOnScopeExit();
        wait.AddLatency(ELatencyType::NandErase);
        NoSleepManager.Wait(ELatencyType::NandRead);
        BusySleep(std::chrono::milliseconds{2});
    }

    const auto elapsed = NoSleepManager.CurrentRunDuration();
    const auto wallTime = std::chrono::steady_clock::now() - before;
    EXPECT_GE(elapsed, std::chrono::milliseconds{4});
    EXPECT_LE(elapsed, wallTime + std::chrono::milliseconds{2});
}

TEST_F(TLatencyManagerTest, DeferredWaitBlocksOnlyAtScopeExit) {
    SleepManager.StartTimekeeping();
    {
        auto wait = SleepManager.WaitOnScopeExit();
        for (int i = 0; i < 5; ++i) {
            wait.AddLatency(ELatencyType::NandErase);
        }
        EXPECT_LT(SleepManager.CurrentRunDuration(), std::chrono::milliseconds{20});
    }
    EXPECT_GE(SleepManager.CurrentRunDuration(), std::chrono::milliseconds{20});
}

TEST_F(TLatencyManagerTest, ManagersTrackTimeIndependently) {
    NoSleepManager.StartTimekeeping();
    NoSleepManager.Wait(ELatencyType::NandErase);
    SleepManager.StartTimekeeping();

    EXPECT_GE(NoSleepManager.CurrentRunDuration(), std::chrono::milliseconds{4});
}

TEST_F(TLatencyManagerTest, RestartExcludesPreviousWait) {
    for (auto* manager : {&SleepManager, &NoSleepManager}) {
        manager->StartTimekeeping();
        manager->Wait(ELatencyType::NandErase);
        const auto previousTime = manager->SimulationTime();

        const auto before = std::chrono::steady_clock::now();
        manager->StartTimekeeping();
        const auto elapsed = manager->CurrentRunDuration();
        EXPECT_LE(elapsed, std::chrono::steady_clock::now() - before);
        EXPECT_GE(manager->SimulationTime(), previousTime);
    }
}

}  // namespace NSimulator::NStats::NTests
