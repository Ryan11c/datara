#pragma once

#include <string_view>

namespace datara {

// throws std::runtime_error if any part of the text isn't a number or it's too big
long long parseInteger(std::string_view text);

}  // namespace datara
