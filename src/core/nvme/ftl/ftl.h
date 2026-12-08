#pragma once

#include <src/core/types.h>

namespace NSimulator {

struct TTranslation {
    PhysicalAddr Address;
    TLatency Latency;
};

class TFtl {
public:
    TTranslation Translate(LogicalAddr logicalPage) const;
};

}  // namespace NSimulator
