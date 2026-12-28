#pragma once

#include <string>

#include <src/core/latencies.h>
#include <src/core/ssd_config.h>

namespace NSimulator {

struct TConfig {
    bool RealTime = false;
    bool CollectStats = true;
    TSsdConfig Ssd;
    TLatencies Latencies;
};

TConfig LoadConfig(const std::string& path);

}  // namespace NSimulator
