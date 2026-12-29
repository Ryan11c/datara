#pragma once

#include "datara/log_record.h"

#include <vector>

namespace datara {

// Uses a fixed seed, so you get the same logs every run.
std::vector<LogRecord> generateLogs(int count);

}  // namespace datara
