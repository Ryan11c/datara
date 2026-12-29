#pragma once

#include "datara/log_record.h"

#include <vector>

namespace datara {

// Generates reproducible records: the same count always gives the same data.
std::vector<LogRecord> generateLogs(int count);

}  // namespace datara
