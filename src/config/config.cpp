#include "config.h"

#include <charconv>
#include <format>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <toml++/toml.hpp>
#include <utility>

#include <src/utils/generic/int_types.h>

namespace NSimulator {

namespace {

const toml::table& ReadSection(const toml::table& cfg, std::string_view name) {
    auto* section = cfg[name].as_table();
    if (!section) {
        throw std::invalid_argument(std::format("Expected a [{}] section", name));
    }
    return *section;
}

bool ReadBool(const toml::table& cfg, std::string_view key) {
    auto value = cfg[key].value_exact<bool>();
    if (!value) {
        throw std::invalid_argument(std::format("Expected a boolean for '{}'", key));
    }
    return *value;
}

usize ReadSize(const toml::table& cfg, std::string_view key) {
    auto value = cfg[key].value_exact<i64>();
    if (!value || *value <= 0 || !std::in_range<usize>(*value)) {
        throw std::invalid_argument(std::format("Expected a positive size for '{}'", key));
    }
    return static_cast<usize>(*value);
}

TDuration ParseDuration(std::string_view str) {
    i64 value;
    auto end = str.data() + str.size();
    auto [ptr, ec] = std::from_chars(str.data(), end, value);

    if (ec != std::errc() || value < 0) {
        throw std::invalid_argument(std::format("Invalid duration: {}", str));
    }

    auto unit = str.substr(ptr - str.data());

    i64 multiplier;

    if (unit == "ns") {
        multiplier = 1;
    } else if (unit == "us") {
        multiplier = 1'000;
    } else if (unit == "ms") {
        multiplier = 1'000'000;
    } else if (unit == "s") {
        multiplier = 1'000'000'000;
    } else {
        throw std::invalid_argument(std::format("Unknown duration unit: {}", str));
    }

    if (value > std::numeric_limits<i64>::max() / multiplier) {
        throw std::overflow_error("Duration overflow");
    }

    return TDuration(value * multiplier);
}

TDuration ReadDuration(const toml::table& cfg, std::string_view key) {
    auto value = cfg[key].value<std::string_view>();
    if (!value) {
        throw std::invalid_argument(std::format("Expected a string for '{}'", key));
    }
    return ParseDuration(*value);
}

}  // namespace

TConfig LoadConfig(const std::string& path) {
    auto cfg = toml::parse_file(path);
    auto& simulation = ReadSection(cfg, "simulation");
    auto& ssd = ReadSection(cfg, "ssd");
    auto& latencies = ReadSection(cfg, "latencies");

    TConfig config;
    config.RealTime = ReadBool(simulation, "real_time");
    config.CollectStats = ReadBool(simulation, "collect_stats");
    config.Ssd.LogicalPageSize = ReadSize(ssd, "logical_page_size");
    config.Ssd.PhysicalPageSize = ReadSize(ssd, "physical_page_size");
    config.Latencies.PcieBytesPerSecond = ReadSize(latencies, "pcie_bytes_per_second");
    config.Latencies.NandRead = ReadDuration(latencies, "nand_read");
    config.Latencies.NandProgram = ReadDuration(latencies, "nand_program");
    config.Latencies.NandErase = ReadDuration(latencies, "nand_erase");
    return config;
}

}  // namespace NSimulator
