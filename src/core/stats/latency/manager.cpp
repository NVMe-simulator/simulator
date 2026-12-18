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

void TLatencyManager::SetUp(const std::string& cfg_path) {
    if (setted_up_) {
        throw std::logic_error("already setted up");
    }
    setted_up_ = true;

    const auto cfg = toml::parse_file(cfg_path);

    static auto write_to_cfg = [&](std::chrono::nanoseconds& to, std::string_view name) -> void {
        auto t = cfg[name].as<std::string_view>();

        if (!t) {
            throw std::invalid_argument(std::format("No {} in latency config", name));
        }

        to = StringToNano(*t);
    };

    write_to_cfg(cfg_.pcie_transfer, "pcie_transfer");
    write_to_cfg(cfg_.nand_read, "nand_read");
    write_to_cfg(cfg_.nand_program, "nand_program");
    write_to_cfg(cfg_.nand_erase, "nand_erase");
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
