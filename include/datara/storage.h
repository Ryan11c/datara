#pragma once

#include "datara/log_record.h"

#include <cstddef>
#include <optional>
#include <unordered_map>
#include <vector>

namespace datara {

class LogStorage {
public:
    void add(LogRecord record);
    const std::vector<LogRecord>& all() const;
    std::optional<LogRecord> byId(int id) const;

private:
    std::vector<LogRecord> records_;
    std::unordered_map<int, size_t> idToOffset_;
};

}  // namespace datara
