#pragma once

#include "datara/storage.h"

#include <cstddef>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace datara {

// these return row positions in LogStorage::all() and not log ids because ids can repeat
class LogIndex {
public:
    void build(const LogStorage& storage);

    std::vector<std::size_t> serviceEquals(const std::string& value) const;
    std::vector<std::size_t> levelEquals(const std::string& value) const;
    std::vector<std::size_t> latencyGreaterThan(long long value) const;
    std::vector<std::size_t> latencyLessThan(long long value) const;
    std::vector<std::size_t> tsGreaterThan(long long value) const;
    std::vector<std::size_t> tsLessThan(long long value) const;

private:
    std::unordered_map<std::string, std::vector<std::size_t>> serviceIndex_;
    std::unordered_map<std::string, std::vector<std::size_t>> levelIndex_;
    std::vector<std::pair<long long, std::size_t>> latencyIndex_;
    std::vector<std::pair<long long, std::size_t>> tsIndex_;
};

}  // namespace datara
