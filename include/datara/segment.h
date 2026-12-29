#pragma once

#include "datara/index.h"
#include "datara/query.h"
#include "datara/storage.h"

#include <limits>
#include <vector>

namespace datara {

// A block of records with its own index and timestamp range, so queries can skip whole blocks.
struct Segment {
    LogStorage storage;
    LogIndex index;
    long long minTs = std::numeric_limits<long long>::max();
    long long maxTs = std::numeric_limits<long long>::min();
};

std::vector<Segment> buildSegments(const std::vector<LogRecord>& records, int segmentSize);

QueryResult executeSegmentedIndexed(const std::vector<Segment>& segments,
                                    const std::vector<Condition>& conditions,
                                    const QueryOptions& options, int& searchedSegments);

}  // namespace datara
