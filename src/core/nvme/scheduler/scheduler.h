#pragma once

#include <src/core/nvme/nand/device.h>
#include <src/core/types.h>

namespace NSimulator {

class TFlashScheduler {
public:
    void Read(PhysicalAddr address);
    void Program(PhysicalAddr address);
    void Erase(BlockAddr block);

private:
    TNandDevice Device_;
};

}  // namespace NSimulator
