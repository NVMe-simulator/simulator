#include "manager.h"

#include <charconv>
#include <format>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <thread>

#include <toml++/toml.hpp>

namespace NSimulator::NStats {

std::chrono::nanoseconds StringToNano(std::string_view str) {
    using namespace std::chrono;

    int64_t value;
    auto end = str.data() + str.size();
    auto [ptr, ec] = std::from_chars(str.data(), end, value);

    if (ec != std::errc{} || value < 0) {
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

    return nanoseconds{value * multiplier};
}

std::chrono::nanoseconds TLatencyManager::GetLatency(ELatencyType type) {
    switch (type) {
        case ELatencyType::kNandErase: {
            return cfg_.nand_erase;
        }
        case ELatencyType::kNandProgram: {
            return cfg_.nand_program;
        }
        case ELatencyType::kNandRead: {
            return cfg_.nand_read;
        }
        case ELatencyType::kPcieTransfer: {
            return cfg_.pcie_transfer;
        }
    }
}

void TLatencyManager::StartTimekeeping() {
    start_ = std::chrono::steady_clock::now();
}

std::chrono::steady_clock::duration TLatencyManager::CurrentRunDuration() const {
    auto ans = std::chrono::steady_clock::now() - start_;

#ifdef NoSleepMode
    ans += total_;
#endif

    return ans;
}

void TLatencyManager::SetUp(const std::string& cfg_path) {
    if (setted_up_) {
        throw std::logic_error("already setted up");
    }
    const auto cfg = toml::parse_file(cfg_path);

    const auto readLatency = [&cfg](std::string_view name) {
        const auto value = cfg[name].value<std::string_view>();
        if (!value) {
            throw std::invalid_argument(std::format("Expected a string for '{}' in latency config", name));
        }
        return StringToNano(*value);
    };

    cfg_ = {
        .pcie_transfer = readLatency("pcie_transfer"),
        .nand_read = readLatency("nand_read"),
        .nand_program = readLatency("nand_program"),
        .nand_erase = readLatency("nand_erase"),
    };
    setted_up_ = true;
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
    total_ += latency;
#else
    std::this_thread::sleep_for(latency);
#endif
}

}
