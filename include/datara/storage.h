#pragma once

#include "datara/log_record.h"

#include <vector>

namespace datara {

class LogStorage {
public:
    void add(LogRecord record);
    const std::vector<LogRecord>& all() const;

private:
    std::vector<LogRecord> records_;
};

}  // namespace datara
