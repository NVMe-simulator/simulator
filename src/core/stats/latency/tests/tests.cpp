#include <gtest/gtest.h>

#include "test_config.h"

#include <chrono>
#include <stdexcept>
#include <string_view>

#include <src/core/stats/latency/manager.h>
#include <toml++/toml.hpp>

namespace NSimulator::NStats::NTests {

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
    auto& manager = TLatencyManager::Instance();
    ASSERT_NO_THROW(manager.SetUp(kConfigPath));

    EXPECT_EQ(manager.GetLatency(ELatencyType::kPcieTransfer), std::chrono::milliseconds{1});
    EXPECT_EQ(manager.GetLatency(ELatencyType::kNandRead), std::chrono::milliseconds{2});
    EXPECT_EQ(manager.GetLatency(ELatencyType::kNandProgram), std::chrono::milliseconds{3});
    EXPECT_EQ(manager.GetLatency(ELatencyType::kNandErase), std::chrono::milliseconds{4});
}

TEST(LatencyManager, Timekeeping1) {
    bool t = false;
#ifdef NoSleepMode
#undef NoSleepMode
    t = true;
#endif
    auto& manager = TLatencyManager::Instance();

    manager.StartTimekeeping();
    manager.Wait(ELatencyType::kNandErase);

    EXPECT_GE(
        manager.CurrentRunDuration(),
        static_cast<std::chrono::nanoseconds>((std::chrono::milliseconds{4}))
    );
    EXPECT_LE(
        manager.CurrentRunDuration(), 
        static_cast<std::chrono::nanoseconds>((std::chrono::milliseconds{6}))
    );

    if (t) {
        #define NoSleepMode 0
    }
}

TEST(LatencyManager, Timekeeping2) {
#define NoSleepMode 0
    auto& manager = TLatencyManager::Instance();

    manager.StartTimekeeping();
    manager.Wait(ELatencyType::kNandErase);

    EXPECT_GE(
        manager.CurrentRunDuration(),
        static_cast<std::chrono::nanoseconds>((std::chrono::milliseconds{4}))
    );
    EXPECT_LE(
        manager.CurrentRunDuration(), 
        static_cast<std::chrono::nanoseconds>((std::chrono::milliseconds{6}))
    );
#undef NoSleepMode
}

}  // namespace NSimulator::NStats::NTests
