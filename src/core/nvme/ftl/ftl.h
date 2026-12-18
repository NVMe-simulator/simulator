#pragma once

#include <src/core/types.h>

namespace NSimulator {

struct TTranslation {
    PhysicalAddr Address;
};

class TFtl {
public:
    TTranslation Translate(LogicalAddr logicalPage) const;
};

}  // namespace NSimulator
