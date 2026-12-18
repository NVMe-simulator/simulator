#pragma once

#include <src/core/types.h>

namespace NSimulator {

class TNandDevice {
public:
    void Read(PhysicalAddr address);
    void Program(PhysicalAddr address);
    void Erase(BlockAddr block);
};

}  // namespace NSimulator
