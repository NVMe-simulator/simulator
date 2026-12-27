#pragma once

#include <src/core/types.h>
#include <src/utils/generic/int_types.h>

namespace NSimulator {

enum class EOpcode {
    Read,
    Write
};

enum class ECompletionStatus {
    Success,
    Error
};

struct TIoCommand {
    EOpcode Opcode;
    TLogicalAddr FirstLba;
    ui64 BlockCount;
};

}  // namespace NSimulator
