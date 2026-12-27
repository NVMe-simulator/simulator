#include "stats.h"

namespace NSimulator {

void TStats::AddIoTime(TDuration duration) {
    IoTime_ += duration;
}

void TStats::AddUserTime(TDuration duration) {
    UserTime_ += duration;
}

TStats TStats::Snapshot(TDuration totalTime) const {
    auto result = *this;
    result.TotalTime_ = totalTime;
    return result;
}

TDuration TStats::IoTime() const {
    return IoTime_;
}

TDuration TStats::UserTime() const {
    return UserTime_;
}

TDuration TStats::TotalTime() const {
    return TotalTime_;
}

}  // namespace NSimulator
