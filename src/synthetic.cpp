#include "datara/synthetic.h"

#include <cstddef>
#include <random>
#include <string>

namespace datara {

std::vector<LogRecord> generateLogs(int count) {
    const std::vector<std::string> services = {"auth",    "payments", "search",
                                               "billing", "checkout", "profile"};
    const std::vector<std::string> levels = {"INFO", "WARN", "ERROR"};
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> serviceDist(0, static_cast<int>(services.size() - 1));
    std::uniform_int_distribution<int> latencyDist(10, 1200);
    std::uniform_int_distribution<int> statusDist(0, 99);

    std::vector<LogRecord> records;
    records.reserve(static_cast<size_t>(count));
    for (int i = 1; i <= count; ++i) {
        const int statusRoll = statusDist(rng);
        const std::string level = statusRoll < 8 ? "ERROR" : (statusRoll < 20 ? "WARN" : "INFO");
        const int status = level == "ERROR" ? 500 : (level == "WARN" ? 429 : 200);
        records.push_back(LogRecord{
            i,
            1713900000LL + i,
            services[static_cast<size_t>(serviceDist(rng))],
            level,
            status,
            latencyDist(rng),
            level == "ERROR" ? "request failed" : "request completed",
        });
    }

    return records;
}

}  // namespace datara
