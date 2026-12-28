#include "simulator.h"

#include <time.h>

#include <algorithm>
#include <chrono>
#include <cstring>
#include <limits>
#include <string>

#include <src/core/interface/command.h>
#include <src/utils/macro/macro.h>

namespace NSimulator {

namespace {

bool IsValidIo(const void* buf, usize count, i64 offset) {
    if (offset < 0 || (!buf && count > 0)) {
        return false;
    }
    return count <= static_cast<ui64>(std::numeric_limits<i64>::max() - offset);
}

}  // namespace

struct TSimulator::TIoTimer {
    TSimulator& Simulator;
    TDuration Start = Simulator.Now();

    ~TIoTimer() noexcept {
        if (Simulator.Config_.CollectStats) {
            Simulator.Stats_.AddIoTime(Simulator.Now() - Start);
        }
        Simulator.LastReturn_ = Simulator.ReadUserClock();
    }
};

TSimulator::TSimulator(const std::string& configPath) : TSimulator(LoadConfig(configPath)) {
}

TSimulator::TSimulator(const TConfig& config)
    : Config_(config), Loop_(TTimeSynchronizer(Config_.RealTime)), Ssd_({Loop_, Config_}) {
    Loop_.StartRealClock();
    LastReturn_ = ReadUserClock();
    ENSURE(LastReturn_, "Cannot read thread CPU time");
}

i64 TSimulator::PRead(void* buf, usize count, i64 offset) {
    if (!IsValidIo(buf, count, offset)) {
        return -1;
    }
    if (count == 0) {
        return 0;
    }

    ProcessUserTime();
    TIoTimer timer{*this};
    if (Loop_.Wait(Ssd_.Read(count, offset)) != ECompletionStatus::Success) {
        return -1;
    }
    ReadPages(buf, count, offset);
    return static_cast<i64>(count);
}

i64 TSimulator::PWrite(const void* buf, usize count, i64 offset) {
    if (!IsValidIo(buf, count, offset)) {
        return -1;
    }
    if (count == 0) {
        return 0;
    }

    ProcessUserTime();
    TIoTimer timer{*this};
    if (Loop_.Wait(Ssd_.Write(count, offset)) != ECompletionStatus::Success) {
        return -1;
    }
    WritePages(buf, count, offset);
    return static_cast<i64>(count);
}

void TSimulator::SyncTime() {
    ProcessUserTime();
    LastReturn_ = ReadUserClock();
}

void TSimulator::ReadPages(void* buf, usize count, ui64 offset) const {
    auto pageSize = Config_.Ssd.LogicalPageSize;
    auto* out = static_cast<ui8*>(buf);
    while (count > 0) {
        auto page = Pages_.find(offset / pageSize);
        auto start = offset % pageSize;
        auto bytes = std::min(count, pageSize - start);
        if (page == Pages_.end()) {
            std::memset(out, 0, bytes);
        } else {
            std::memcpy(out, page->second.data() + start, bytes);
        }
        out += bytes;
        offset += bytes;
        count -= bytes;
    }
}

void TSimulator::WritePages(const void* buf, usize count, ui64 offset) {
    auto pageSize = Config_.Ssd.LogicalPageSize;
    auto* in = static_cast<const ui8*>(buf);
    while (count > 0) {
        auto& page = Pages_.try_emplace(offset / pageSize, pageSize).first->second;
        auto start = offset % pageSize;
        auto bytes = std::min(count, pageSize - start);
        std::memcpy(page.data() + start, in, bytes);
        in += bytes;
        offset += bytes;
        count -= bytes;
    }
}

TDuration TSimulator::Now() const {
    return Loop_.Now();
}

TStats TSimulator::Stats() const {
    if (!Config_.CollectStats) {
        return {};
    }
    return Stats_.Snapshot(Loop_.Now());
}

void TSimulator::ProcessUserTime() {
    auto current = ReadUserClock();
    ENSURE(LastReturn_ && current, "Cannot read thread CPU time");
    auto userTime = *current - *LastReturn_;
    auto elapsed = Config_.RealTime ? *current - Loop_.Now() : userTime;
    Loop_.AdvanceTime(elapsed);
    if (Config_.CollectStats) {
        Stats_.AddUserTime(userTime);
    }
}

std::optional<TDuration> TSimulator::ReadUserClock() const noexcept {
    if (Config_.RealTime) {
        return Loop_.ElapsedRealTime();
    }

    timespec time;
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &time) != 0) {
        return std::nullopt;
    }
    return std::chrono::seconds(time.tv_sec) + TDuration(time.tv_nsec);
}

}  // namespace NSimulator
