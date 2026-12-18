#include <gtest/gtest.h>
#include <test_config.h>

#include <chrono>
#include <stdexcept>
#include <string_view>
#include <toml++/toml.hpp>

#include <src/core/stats/latency/manager.h>

namespace NSimulator::NStats::NTests {
namespace {

TLatencyManager& ConfiguredManager() {
    static auto& instance = []() -> TLatencyManager& {
        auto& manager = TLatencyManager::Instance();
        manager.SetUp(kConfigPath);
        return manager;
    }();
    return instance;
}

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

TEST(LatencyManager, ReturnsSameInstance) {
    EXPECT_EQ(&TLatencyManager::Instance(), &TLatencyManager::Instance());
}

TEST(LatencyConfig, ReadsPcieTransfer) {
    const auto config = toml::parse_file(kConfigPath);
    const auto delay = config["pcie_transfer"].value<std::string_view>();
    ASSERT_TRUE(delay.has_value());
    EXPECT_EQ(*delay, "1ms");
}

TEST(LatencyManager, LoadsAllLatencies) {
    auto& manager = ConfiguredManager();

    EXPECT_EQ(manager.GetLatency(ELatencyType::PcieTransfer), std::chrono::milliseconds{1});
    EXPECT_EQ(manager.GetLatency(ELatencyType::NandRead), std::chrono::milliseconds{2});
    EXPECT_EQ(manager.GetLatency(ELatencyType::NandProgram), std::chrono::milliseconds{3});
    EXPECT_EQ(manager.GetLatency(ELatencyType::NandErase), std::chrono::milliseconds{4});
}

#ifdef NoSleepMode
TEST(LatencyManager, WaitAddsLatencyWithoutSleeping) {
    auto& manager = ConfiguredManager();
    const auto before = std::chrono::steady_clock::now();
    manager.StartTimekeeping();
    manager.WaitForEach(ELatencyType::PcieTransfer, 1000);
    const auto elapsed = manager.CurrentRunDuration();
    const auto wallTime = std::chrono::steady_clock::now() - before;

    EXPECT_LT(wallTime, std::chrono::seconds{1});
    EXPECT_GE(elapsed, std::chrono::seconds{1});
    EXPECT_LE(elapsed, wallTime + std::chrono::seconds{1});
}
#else
TEST(LatencyManager, WaitSleepsForConfiguredLatency) {
    auto& manager = ConfiguredManager();
    const auto before = std::chrono::steady_clock::now();
    manager.StartTimekeeping();
    manager.WaitForEach(ELatencyType::PcieTransfer, 4);
    const auto elapsed = manager.CurrentRunDuration();
    const auto wallTime = std::chrono::steady_clock::now() - before;

    EXPECT_GE(elapsed, std::chrono::milliseconds{4});
    EXPECT_LE(elapsed, wallTime);
}
#endif

TEST(LatencyManager, RestartExcludesPreviousWait) {
    auto& manager = ConfiguredManager();
    manager.StartTimekeeping();
    manager.Wait(ELatencyType::NandErase);
    EXPECT_GE(manager.CurrentRunDuration(), std::chrono::milliseconds{4});

    const auto before = std::chrono::steady_clock::now();
    manager.StartTimekeeping();
    const auto elapsed = manager.CurrentRunDuration();
    EXPECT_LE(elapsed, std::chrono::steady_clock::now() - before);
}

}  // namespace NSimulator::NStats::NTests
