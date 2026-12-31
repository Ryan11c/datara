#include "datara/number.h"

#include <charconv>
#include <stdexcept>
#include <string>
#include <system_error>

namespace datara {

long long parseInteger(std::string_view text) {
    long long value = 0;
    const char* end = text.data() + text.size();
    const auto [ptr, ec] = std::from_chars(text.data(), end, value);
    if (ec != std::errc{} || ptr != end) {
        throw std::runtime_error("Invalid number: '" + std::string(text) + "'");
    }
    return value;
}

}  // namespace datara
