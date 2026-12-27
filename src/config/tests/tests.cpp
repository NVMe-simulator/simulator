#include <gtest/gtest.h>
#include <test_config.h>

#include <chrono>
#include <format>
#include <fstream>
#include <stdexcept>
#include <string_view>

#include <src/config/config.h>

namespace NSimulator::NTests {

using std::chrono_literals::operator""ms;
using std::chrono_literals::operator""ns;
using std::chrono_literals::operator""s;
using std::chrono_literals::operator""us;

namespace {

TConfig LoadWithInvalidDuration(std::string_view duration) {
    std::ofstream(kInvalidConfigPath) << std::format(R"(
[simulation]
real_time = false
collect_stats = true

[ssd]
logical_page_size = 512
physical_page_size = 512

[latencies]
pcie_bytes_per_second = 1_000_000_000
nand_read = "{}"
nand_program = "3ms"
nand_erase = "4ms"
)",
                                                     duration);
    return LoadConfig(kInvalidConfigPath);
}

}  // namespace

TEST(Config, ParsesDurations) {
    auto config = LoadConfig(kConfigPath);
    EXPECT_EQ(config.Latencies.PcieBytesPerSecond, 4'000'000'000);
    EXPECT_EQ(config.Latencies.NandRead, 67us);
    EXPECT_EQ(config.Latencies.NandProgram, 67ms);
    EXPECT_EQ(config.Latencies.NandErase, 67s);
}

TEST(Config, RejectsInvalidDurations) {
    for (auto* duration : {"ns", "-1us", ".0ns", "10", "1min"}) {
        EXPECT_THROW(LoadWithInvalidDuration(duration), std::invalid_argument);
    }
    EXPECT_THROW(LoadWithInvalidDuration("100000000000s"), std::overflow_error);
}

TEST(Config, LoadsModeAndLatencies) {
    auto real = LoadConfig(kRealTimeConfigPath);
    auto fast = LoadConfig(kConfigPath);
    EXPECT_TRUE(real.RealTime);
    EXPECT_FALSE(fast.RealTime);
    EXPECT_FALSE(real.CollectStats);
    EXPECT_TRUE(fast.CollectStats);
    EXPECT_EQ(real.Ssd.LogicalPageSize, 8192);
    EXPECT_EQ(real.Ssd.PhysicalPageSize, 8192);
    EXPECT_EQ(fast.Ssd.LogicalPageSize, 512);
    EXPECT_EQ(fast.Ssd.PhysicalPageSize, 512);
    EXPECT_EQ(real.Latencies.PcieBytesPerSecond, 1'000'000'000);
    EXPECT_EQ(real.Latencies.NandRead, 67ns);
    EXPECT_EQ(real.Latencies.NandProgram, 3ms);
    EXPECT_EQ(real.Latencies.NandErase, 4ms);
}

}  // namespace NSimulator::NTests
