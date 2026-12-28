#pragma once

#include <optional>
#include <string>
#include <unordered_map>

#include <src/config/config.h>
#include <src/core/event_loop/event_loop.h>
#include <src/core/page.h>
#include <src/core/ssd.h>
#include <src/core/types.h>
#include <src/stats/stats.h>
#include <src/utils/generic/int_types.h>

namespace NSimulator {

class TSimulator {
public:
    explicit TSimulator(const std::string& configPath);
    explicit TSimulator(const TConfig& config);

    i64 PRead(void* buf, usize count, i64 offset);
    i64 PWrite(const void* buf, usize count, i64 offset);

    void SyncTime();
    TDuration Now() const;
    TStats Stats() const;

private:
    struct TIoTimer;

    void ProcessUserTime();
    std::optional<TDuration> ReadUserClock() const noexcept;
    void ReadPages(void* buf, usize count, ui64 offset) const;
    void WritePages(const void* buf, usize count, ui64 offset);

    TConfig Config_;
    TEventLoop Loop_;
    TStats Stats_;
    TSsd Ssd_;
    std::optional<TDuration> LastReturn_;

    // TODO: Mb it is better to store data in NAND to test error correction algorithms?
    std::unordered_map<ui64, TPage> Pages_;
};

}  // namespace NSimulator
