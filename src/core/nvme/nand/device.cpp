#include "device.h"

namespace NSimulator {

TNandDevice::TNandDevice(TSimulationContext context) : Context_(context) {
}

// TODO(nand): calibrate array timings
TOperation<> TNandDevice::Read(TPhysicalAddr) {
    co_await Context_.Loop.Sleep(Context_.Config.Latencies.NandRead);
}

TOperation<> TNandDevice::Program(TPhysicalAddr) {
    co_await Context_.Loop.Sleep(Context_.Config.Latencies.NandProgram);
}

TOperation<> TNandDevice::Erase(TBlockAddr) {
    co_await Context_.Loop.Sleep(Context_.Config.Latencies.NandErase);
}

}  // namespace NSimulator
