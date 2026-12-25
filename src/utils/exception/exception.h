#pragma once

#include <source_location>
#include <stdexcept>
#include <string>
#include <string_view>

namespace NSimulator {

class TException : public std::runtime_error {
public:
    explicit TException(const std::string& message, std::source_location location = std::source_location::current());

    TException(std::string_view message, std::string_view condition,
               std::source_location location = std::source_location::current());

    std::source_location Location() const;

private:
    std::source_location Location_;
};

}  // namespace NSimulator
