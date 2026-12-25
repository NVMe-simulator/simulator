#pragma once

#include <src/utils/exception/exception.h>

#define ENSURE(condition, message)                                 \
    do {                                                           \
        if (!static_cast<bool>(condition)) {                       \
            throw ::NSimulator::TException((message), #condition); \
        }                                                          \
    } while (false)
