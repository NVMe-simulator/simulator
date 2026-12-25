#pragma once

class TMoveOnly {
public:
    TMoveOnly(const TMoveOnly&) = delete;
    TMoveOnly& operator=(const TMoveOnly&) = delete;

protected:
    TMoveOnly() = default;
    TMoveOnly(TMoveOnly&&) noexcept = default;
    TMoveOnly& operator=(TMoveOnly&&) noexcept = default;
    ~TMoveOnly() = default;
};
