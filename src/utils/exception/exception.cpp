#include "exception.h"

#include <string>
namespace NSimulator {

TException::TException(const std::string& message, std::source_location location)
    : std::runtime_error(message), Location_(location) {
}

TException::TException(std::string_view message, std::string_view condition, std::source_location location)
    : std::runtime_error(std::string(location.file_name()) + ":" + std::to_string(location.line()) + ": " +
                         std::string(message) + " [" + std::string(condition) + "]"),
      Location_(location) {
}

std::source_location TException::Location() const {
    return Location_;
}

}  // namespace NSimulator
