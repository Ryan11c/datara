#include <benchmark/benchmark.h>

#include <cstdint>
#include <utility>

#include "datara/index.h"
#include "datara/query.h"
#include "datara/segment.h"
#include "datara/storage.h"
#include "datara/synthetic.h"

namespace {

constexpr int kSegmentCount = 10;
constexpr const char* kQuery = "level = ERROR AND latency > 1190";

datara::LogStorage makeStorage(int count) {
    datara::LogStorage storage;
    for (auto& record : datara::generateLogs(count)) {
        storage.add(std::move(record));
    }
    return storage;
}

datara::QueryOptions makeOptions(bool useThreads) {
    datara::QueryOptions options;
    options.limit = 10;
    options.useThreads = useThreads;
    return options;
}

void BM_IndexBuild(benchmark::State& state) {
    const auto storage = makeStorage(static_cast<int>(state.range(0)));
    for (auto _ : state) {
        datara::LogIndex index;
        index.build(storage);
        benchmark::DoNotOptimize(index);
    }
    state.SetItemsProcessed(state.iterations() * state.range(0));
}

void BM_QueryNaive(benchmark::State& state) {
    const auto storage = makeStorage(static_cast<int>(state.range(0)));
    const auto conditions = datara::parseQuery(kQuery);
    const auto options = makeOptions(false);
    for (auto _ : state) {
        benchmark::DoNotOptimize(datara::executeNaive(storage, conditions, options));
    }
    state.SetItemsProcessed(state.iterations() * state.range(0));
}

void BM_QueryIndexed(benchmark::State& state) {
    const auto storage = makeStorage(static_cast<int>(state.range(0)));
    datara::LogIndex index;
    index.build(storage);
    const auto conditions = datara::parseQuery(kQuery);
    const auto options = makeOptions(state.range(1) != 0);
    for (auto _ : state) {
        benchmark::DoNotOptimize(datara::executeIndexed(storage, index, conditions, options));
    }
}

void BM_QuerySegmented(benchmark::State& state) {
    const int count = static_cast<int>(state.range(0));
    const auto segments = datara::buildSegments(datara::generateLogs(count), count / kSegmentCount);
    const auto conditions = datara::parseQuery(kQuery);
    const auto options = makeOptions(true);
    int searched = 0;
    for (auto _ : state) {
        benchmark::DoNotOptimize(
            datara::executeSegmentedIndexed(segments, conditions, options, searched));
    }
    state.counters["segments_searched"] = searched;
}

// Need UseRealTime here, otherwise time spent in our own threads doesn't get counted.
constexpr std::int64_t kSmall = 100'000;
constexpr std::int64_t kLarge = 1'000'000;
BENCHMARK(BM_IndexBuild)->Arg(kSmall)->Arg(kLarge)->Unit(benchmark::kMillisecond);
BENCHMARK(BM_QueryNaive)->Arg(kSmall)->Arg(kLarge)->Unit(benchmark::kMicrosecond);
BENCHMARK(BM_QueryIndexed)
    ->ArgNames({"rows", "threads"})
    ->ArgsProduct({{kSmall, kLarge}, {0, 1}})
    ->UseRealTime()
    ->Unit(benchmark::kMicrosecond);
BENCHMARK(BM_QuerySegmented)
    ->Arg(kSmall)
    ->Arg(kLarge)
    ->UseRealTime()
    ->Unit(benchmark::kMicrosecond);

}  // namespace
