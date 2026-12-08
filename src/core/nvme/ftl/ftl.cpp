#include "ftl.h"

namespace NSimulator {

// TODO(ftl): replace direct mapping with logical-to-physical map
TTranslation TFtl::Translate(LogicalAddr logicalPage) const {
    return {logicalPage, TLatency::zero()};
}

}  // namespace NSimulator
