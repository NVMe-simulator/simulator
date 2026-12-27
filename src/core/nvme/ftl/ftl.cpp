#include "ftl.h"

namespace NSimulator {

// TODO(ftl): replace direct mapping with logical-to-physical map
TPhysicalAddr TFtl::Translate(TLogicalAddr logicalPage) const {
    return {logicalPage.Value};
}

}  // namespace NSimulator
