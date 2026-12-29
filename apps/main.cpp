#include "datara/index.h"
#include "datara/parser.h"
#include "datara/query.h"
#include "datara/storage.h"

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace datara;

namespace {
std::string argValue(int argc, char** argv, const std::string& name,
                     const std::string& fallback = "") {
    for (int i = 1; i < argc - 1; ++i) {
        if (argv[i] == name) {
            return argv[i + 1];
        }
    }

    return fallback;
}

std::string jsonEscape(const std::string& input) {
    std::string output;
    for (char ch : input) {
        if (ch == '"') {
            output += "\\\"";
        } else if (ch == '\\') {
            output += "\\\\";
        } else {
            output += ch;
        }
    }
    return output;
}

void printRecord(const LogRecord& record) {
    std::cout << "{";
    std::cout << "\"id\":" << record.id << ",";
    std::cout << "\"ts\":" << record.ts << ",";
    std::cout << "\"service\":\"" << jsonEscape(record.service) << "\",";
    std::cout << "\"level\":\"" << jsonEscape(record.level) << "\",";
    std::cout << "\"status\":" << record.status << ",";
    std::cout << "\"latency\":" << record.latency << ",";
    std::cout << "\"message\":\"" << jsonEscape(record.message) << "\"";
    std::cout << "}";
}

void printJson(const QueryResult& result, const std::string& mode) {
    std::cout << "{";
    std::cout << "\"mode\":\"" << mode << "\",";
    std::cout << "\"count\":" << result.total << ",";
    std::cout << "\"page\":" << result.page << ",";
    std::cout << "\"limit\":" << result.limit << ",";
    std::cout << "\"tookMs\":" << result.tookMs << ",";
    if (!result.aggregate.empty()) {
        std::cout << "\"aggregate\":\"" << jsonEscape(result.aggregate) << "\",";
        std::cout << "\"groups\":[";
        for (size_t i = 0; i < result.groups.size(); ++i) {
            if (i > 0) {
                std::cout << ",";
            }
            std::cout << "{\"key\":\"" << jsonEscape(result.groups[i].first)
                      << "\",\"value\":" << result.groups[i].second << "}";
        }
        std::cout << "],";
    }
    std::cout << "\"results\":[";

    for (size_t i = 0; i < result.records.size(); ++i) {
        if (i > 0) {
            std::cout << ",";
        }
        printRecord(result.records[i]);
    }

    std::cout << "]}" << std::endl;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const std::string file = argValue(argc, argv, "--file");
        const std::string query = argValue(argc, argv, "--query");
        const std::string mode = argValue(argc, argv, "--mode", "indexed");
        QueryOptions options;
        options.page = std::stoi(argValue(argc, argv, "--page", "1"));
        options.limit = std::stoi(argValue(argc, argv, "--limit", "100"));
        options.aggregate = argValue(argc, argv, "--aggregate", "");
        options.useThreads = mode != "indexed_single";

        if (file.empty()) {
            throw std::runtime_error(
                "Usage: datara --file data/logs.json --query \"service = auth AND latency > 100\" "
                "[--mode indexed|naive] [--page 1 --limit 50] [--aggregate count_by_service]");
        }

        LogStorage storage;
        for (const auto& record : parseLogsFile(file)) {
            storage.add(record);
        }

        const auto conditions = parseQuery(query);
        if (mode == "naive") {
            printJson(executeNaive(storage, conditions, options), mode);
            return 0;
        }

        LogIndex index;
        index.build(storage);
        printJson(executeIndexed(storage, index, conditions, options),
                  options.useThreads ? "indexed_threaded" : "indexed_single");
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << std::endl;
        return 1;
    }
}
