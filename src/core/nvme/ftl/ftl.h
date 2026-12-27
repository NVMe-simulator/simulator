#pragma once

#include <src/core/types.h>

namespace NSimulator {

class TFtl {
public:
    TPhysicalAddr Translate(TLogicalAddr logicalPage) const;
};

}  // namespace NSimulator
