// How long does it take just to ASK for the time?
// Later we'll add our own counter read here and compare.
#include <benchmark/benchmark.h>
#include <chrono>
#include <ctime>

static void BM_steady_clock_now(benchmark::State& state) {
    for (auto _ : state) {
        auto t = std::chrono::steady_clock::now();
        benchmark::DoNotOptimize(t);   // stop the compiler deleting the call
    }
}
BENCHMARK(BM_steady_clock_now);

static void BM_clock_gettime_monotonic(benchmark::State& state) {
    timespec ts{};
    for (auto _ : state) {
        clock_gettime(CLOCK_MONOTONIC, &ts);
        benchmark::DoNotOptimize(ts);
    }
}
BENCHMARK(BM_clock_gettime_monotonic);

BENCHMARK_MAIN();
