#pragma once

#include "datara/log_record.h"

#include <string>
#include <vector>

namespace datara {

std::vector<LogRecord> parseLogsFile(const std::string& path);

}  // namespace datara
