#include "manager.h"

#include <charconv>
#include <format>
#include <limits>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <toml++/toml.hpp>

namespace NSimulator::NStats {

std::chrono::nanoseconds StringToNano(std::string_view str) {
    int64_t value;
    auto end = str.data() + str.size();
    auto [ptr, ec] = std::from_chars(str.data(), end, value);

    if (ec != std::errc() || value < 0) {
        throw std::invalid_argument(std::format("Invalid duration: {}", str));
    }

    auto unit = str.substr(ptr - str.data());

    int64_t multiplier;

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

    if (value > std::numeric_limits<int64_t>::max() / multiplier) {
        throw std::overflow_error("Duration overflow");
    }

    return std::chrono::nanoseconds{value * multiplier};
}

std::chrono::nanoseconds TLatencyManager::GetLatency(ELatencyType type) {
    switch (type) {
        case ELatencyType::NandErase: {
            return Config_.NandErase;
        }
        case ELatencyType::NandProgram: {
            return Config_.NandProgram;
        }
        case ELatencyType::NandRead: {
            return Config_.NandRead;
        }
        case ELatencyType::PcieTransfer: {
            return Config_.PcieTransfer;
        }
    }
}

void TLatencyManager::StartTimekeeping() {
#ifdef NoSleepMode
    Total_ = std::chrono::nanoseconds::zero();
#endif
    Start_ = std::chrono::steady_clock::now();
}

std::chrono::steady_clock::duration TLatencyManager::CurrentRunDuration() const {
    auto elapsed = std::chrono::steady_clock::now() - Start_;

#ifdef NoSleepMode
    elapsed += Total_;
#endif

    return elapsed;
}

void TLatencyManager::SetUp(const std::string& configPath) {
    if (IsConfigured_) {
        throw std::logic_error("Latency manager already configured");
    }
    const auto cfg = toml::parse_file(configPath);

    const auto readLatency = [&cfg](std::string_view name) {
        const auto value = cfg[name].value<std::string_view>();
        if (!value) {
            throw std::invalid_argument(std::format("Expected a string for '{}' in latency config", name));
        }
        return StringToNano(*value);
    };

    Config_ = {
        .PcieTransfer = readLatency("pcie_transfer"),
        .NandRead = readLatency("nand_read"),
        .NandProgram = readLatency("nand_program"),
        .NandErase = readLatency("nand_erase"),
    };
    IsConfigured_ = true;
}

TLatencyManager& TLatencyManager::Instance() {
    static TLatencyManager manager;
    return manager;
}

void TLatencyManager::Wait(ELatencyType type) {
    Wait(GetLatency(type));
}

void TLatencyManager::WaitForEach(ELatencyType type, uint64_t iters) {
    Wait(GetLatency(type) * iters);
}

void TLatencyManager::Wait(std::chrono::nanoseconds latency) {
#ifdef NoSleepMode
    Total_ += latency;
#else
    std::this_thread::sleep_for(latency);
#endif
}

}  // namespace NSimulator::NStats
