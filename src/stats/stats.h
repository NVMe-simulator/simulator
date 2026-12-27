#pragma once

#include <src/core/types.h>

namespace NSimulator {

struct TStats {
    void AddIoTime(TDuration duration);
    void AddUserTime(TDuration duration);
    TStats Snapshot(TDuration totalTime) const;

    TDuration IoTime() const;
    TDuration UserTime() const;
    TDuration TotalTime() const;

private:
    TDuration TotalTime_ = TDuration::zero();
    TDuration IoTime_ = TDuration::zero();
    TDuration UserTime_ = TDuration::zero();
};

}  // namespace NSimulator
