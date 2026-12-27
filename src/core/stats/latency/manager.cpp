#include "manager.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <limits>
#include <stdexcept>
#include <string>
#include <system_error>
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

namespace {

constexpr auto kClockThreshold = std::chrono::nanoseconds{100};

void BusyLoop(uint64_t iterations) {
    for (uint64_t i = 0; i < iterations; ++i) {
        asm volatile("" ::: "memory");
    }
}

double IterationsPerNs() {
    static const double kIterationsPerNs = [] {
        constexpr uint64_t kCalibrationIterations = 1'000'000;
        const auto start = std::chrono::steady_clock::now();
        BusyLoop(kCalibrationIterations);
        const auto elapsed = std::chrono::steady_clock::now() - start;
        return kCalibrationIterations / std::chrono::duration<double, std::nano>(elapsed).count();
    }();
    return kIterationsPerNs;
}

}  // namespace

void BusySleep(std::chrono::nanoseconds ns) {
    if (ns <= std::chrono::nanoseconds::zero()) {
        return;
    }

    if (ns < kClockThreshold) {
        BusyLoop(static_cast<uint64_t>(std::ceil(IterationsPerNs() * ns.count())));
        return;
    }

    const auto start = std::chrono::steady_clock::now();
    while (std::chrono::steady_clock::now() - start < ns) {
    }
}

bool TLatencyManager::IsRealTime() const {
    return !Config_.NoSleep;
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
    RunStart_ = SimulationTime();
}

std::chrono::steady_clock::time_point TLatencyManager::SimulationTime() const {
    return std::chrono::steady_clock::now() + VirtualTimeOffset_;
}

std::chrono::steady_clock::duration TLatencyManager::CurrentRunDuration() const {
    return SimulationTime() - RunStart_;
}

namespace {

constexpr std::string_view kNoSleepConfigFieldName = "no_sleep";
constexpr std::string_view kPcieTransferConfigFieldName = "pcie_transfer";
constexpr std::string_view kNandReadConfigFieldName = "nand_read";
constexpr std::string_view kNandProgramConfigFieldName = "nand_program";
constexpr std::string_view kNandEraseConfigFieldName = "nand_erase";

}  // namespace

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

    const auto readBool = [&cfg](std::string_view name) {
        const auto value = cfg[name].value<bool>();
        if (!value) {
            throw std::invalid_argument(std::format("Expected a boolean for '{}' in latency config", name));
        }
        return *value;
    };

    Config_ = {
        .NoSleep = readBool(kNoSleepConfigFieldName),
        .PcieTransfer = readLatency(kPcieTransferConfigFieldName),
        .NandRead = readLatency(kNandReadConfigFieldName),
        .NandProgram = readLatency(kNandProgramConfigFieldName),
        .NandErase = readLatency(kNandEraseConfigFieldName),
    };
    if (!Config_.NoSleep) {
        IterationsPerNs();
    }
    IsConfigured_ = true;
}

TLatencyManager& TLatencyManager::Instance() {
    static TLatencyManager manager;
    return manager;
}

TLatencyManager::TDeferredWait TLatencyManager::WaitOnScopeExit() & {
    return TDeferredWait(*this);
}

TLatencyManager::TDeferredWait::TDeferredWait(TLatencyManager& manager) : Manager_(manager) {
}

void TLatencyManager::TDeferredWait::AddLatency(ELatencyType type) {
    const auto start = std::max(Deadline_, Manager_.SimulationTime());
    const auto latency = Manager_.GetLatency(type);
    if (start > std::chrono::steady_clock::time_point::max() - latency) {
        throw std::overflow_error("Wait deadline overflow");
    }
    Deadline_ = start + latency;
}

TLatencyManager::TDeferredWait::~TDeferredWait() {
    const auto now = Manager_.SimulationTime();
    if (Deadline_ > now) {
        Manager_.Wait(Deadline_ - now);
    }
}

void TLatencyManager::Wait(ELatencyType type) {
    Wait(GetLatency(type));
}

void TLatencyManager::WaitForEach(ELatencyType type, uint64_t iters) {
    Wait(GetLatency(type) * iters);
}

void TLatencyManager::Wait(std::chrono::nanoseconds latency) {
    if (Config_.NoSleep) {
        VirtualTimeOffset_ += latency;
    } else {
        BusySleep(latency);
    }
}

}  // namespace NSimulator::NStats
