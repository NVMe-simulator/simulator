#pragma once

#include <stdint.h>

#include <src/core/types.h>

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
    LogicalAddr FirstLba;
    uint64_t BlockCount;
};

}  // namespace NSimulator
