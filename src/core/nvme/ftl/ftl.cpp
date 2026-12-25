#include "ftl.h"

namespace NSimulator {

// TODO(ftl): replace direct mapping with logical-to-physical map
TTranslation TFtl::Translate(TLogicalAddr logicalPage) const {
    return {TPhysicalAddr{logicalPage.Value}, TLatency::zero()};
}

}  // namespace NSimulator
