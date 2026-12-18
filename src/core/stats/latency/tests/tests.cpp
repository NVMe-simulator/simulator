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
    EXPECT_EQ(*delay, "100ms");
}

}  // namespace NSimulator::NStats::NTests
