#include "datara/storage.h"

#include <utility>

namespace datara {

void LogStorage::add(LogRecord record) {
    records_.push_back(std::move(record));
}

const std::vector<LogRecord>& LogStorage::all() const {
    return records_;
}

}  // namespace datara
