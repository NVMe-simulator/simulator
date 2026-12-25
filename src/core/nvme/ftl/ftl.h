#pragma once

#include <src/core/types.h>

namespace NSimulator {

struct TTranslation {
    TPhysicalAddr Address;
    TLatency Latency;
};

class TFtl {
public:
    TTranslation Translate(TLogicalAddr logicalPage) const;
};

}  // namespace NSimulator
