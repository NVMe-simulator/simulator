#include "ssd.h"

namespace NSimulator {

TSsd::TSsd(TSimulationContext context)
    : Driver_(Queues_, context.Config.Ssd.LogicalPageSize), Controller_(Queues_, context) {
}

TOperation<ECompletionStatus> TSsd::Read(usize count, ui64 offset) {
    return Execute(EOpcode::Read, count, offset);
}

TOperation<ECompletionStatus> TSsd::Write(usize count, ui64 offset) {
    return Execute(EOpcode::Write, count, offset);
}

TOperation<ECompletionStatus> TSsd::Execute(EOpcode opcode, usize count, ui64 offset) {
    Driver_.Submit(opcode, count, offset);
    co_await Controller_.ProcessOne();
    co_return Driver_.Complete();
}

}  // namespace NSimulator
