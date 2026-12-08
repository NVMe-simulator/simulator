#pragma once

#include <stdint.h>

namespace NSimulator {

// TODO: move kPageSize to user params config
// need to think about what config will be represented like and how user can change it
constexpr uint64_t kPageSize = 4096;

}  // namespace NSimulator
