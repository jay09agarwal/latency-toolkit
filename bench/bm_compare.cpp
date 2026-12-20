// bench/bm_compare.cpp
// ---------------------------------------------------------------
// Same operations as examples/05_bench.cpp, measured by Google Benchmark.
// Only the harness differs; the operation code is identical.
// Compare "Time" here with the p50 column of 05_bench.
// ---------------------------------------------------------------
#include <benchmark/benchmark.h>
#include "lt/bench.hpp"   // lt::make_opaque, lt::do_not_optimize

#include <cstdint>

constexpr std::uint64_t K = 0x9E3779B97F4A7C15ULL;

// Divisor read at run time so the compiler can't turn `/ d` into a multiply.
static std::uint64_t runtime_divisor() {
    volatile std::uint64_t vd = 7;
    return vd;
}

// 0. Empty loop: Google Benchmark's own per-iteration cost.
static void BM_Empty(benchmark::State& state) {
    for (auto _ : state) {
        asm volatile("");
    }
}
BENCHMARK(BM_Empty);

// 1. Add latency: 8 chained adds per iteration on a local (divide Time by 8).
static void BM_AddChain8(benchmark::State& state) {
    std::uint64_t v = K;
    for (auto _ : state) {
        v = v + 1; lt::make_opaque(v);
        v = v + 1; lt::make_opaque(v);
        v = v + 1; lt::make_opaque(v);
        v = v + 1; lt::make_opaque(v);
        v = v + 1; lt::make_opaque(v);
        v = v + 1; lt::make_opaque(v);
        v = v + 1; lt::make_opaque(v);
        v = v + 1; lt::make_opaque(v);
    }
    lt::do_not_optimize(v);
}
BENCHMARK(BM_AddChain8);

// 2. Divide latency: one chained divide + XOR per iteration.
static void BM_DivChain(benchmark::State& state) {
    const std::uint64_t d = runtime_divisor();
    std::uint64_t v = K;
    for (auto _ : state) {
        v = (v / d) ^ K;
        lt::make_opaque(v);
    }
    lt::do_not_optimize(v);
}
BENCHMARK(BM_DivChain);

// 3. Divide throughput: an independent divide per iteration.
static void BM_DivIndep(benchmark::State& state) {
    const std::uint64_t d = runtime_divisor();
    for (auto _ : state) {
        std::uint64_t v = K;
        lt::make_opaque(v);
        lt::do_not_optimize(v / d);
    }
}
BENCHMARK(BM_DivIndep);

BENCHMARK_MAIN();