# Datara

Datara started as a log query engine I wrote in C++. I'm now turning it into a flight recorder for vehicle data: something that takes in messages from a lot of sensors at once, writes them to disk without slowing anything down, and can recover the file if it crashes halfway through.

The query engine works. The recorder is what I'm building next.

## Running it

You'll need CMake 3.24 or newer, Ninja and a C++20 compiler. The first build downloads GoogleTest and Google Benchmark.

```sh
cmake --preset release
cmake --build --preset release
./build/release/datara --file data/logs.json --query "service = auth AND latency > 100"
```

You can filter on `service`, `level`, `status`, `latency` and `ts` with `=`, `>` and `<`, and join filters with `AND`. `service` and `level` only work with `=`.

Other flags:

- `--mode naive` scans every record, and `--mode indexed_single` uses the indexes on one thread. The default uses the indexes with threads.
- `--aggregate` takes `count`, `count_by_service` or `avg_latency_by_service`.
- `--page` and `--limit` page through the results.

## Tests

```sh
ctest --preset release
```

There are also `debug`, `asan` and `tsan` presets. Configure and build them the same way. The last two run the tests with the address and thread sanitizers.

## Benchmarks

```sh
./build/release/benchmarks/datara_benchmarks
```

Median times for `level = ERROR AND latency > 1190` on my Mac:

| Rows | Full scan | Indexed, one thread | Indexed, threaded |
|---|---|---|---|
| 100,000 | 309 µs | 14 µs | 39 µs |
| 1,000,000 | 3,078 µs | 158 µs | 195 µs |

The threaded version loses to the single-threaded one here. It starts new threads for every query, and the lookups are too short to make up for that. A thread pool is on the list.
