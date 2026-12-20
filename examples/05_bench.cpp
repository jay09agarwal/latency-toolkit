// examples/05_bench.cpp
// ---------------------------------------------------------------
// Validate the harness, then measure one instruction's LATENCY
// (dependency chain) and THROUGHPUT (independent ops) separately.
// ---------------------------------------------------------------
#include "lt/bench.hpp"
#include "lt/timer.hpp"

#include <cstdint>
#include <cstdio>

int main() {
    std::printf("Calibration ratio: %.5f\n", lt::check_calibration());
    lt::warm_up();

    // Divisor read at run time: the compiler can't turn `/ d` into a multiply.
    volatile std::uint64_t vd = 7;
    const std::uint64_t d = vd;

    constexpr std::uint64_t K = 0x9E3779B97F4A7C15ULL;   // keeps x large
    std::uint64_t x = K;

    // 0. Baseline: the harness's own per-iteration cost.
    const lt::BenchResult base = lt::bench([] {});

    // 1. Add LATENCY: each add depends on the previous one.
    //    make_opaque stops the compiler from turning N adds into one `x += N`.
    const lt::BenchResult add_chain = lt::bench([&] {
        x = x + 1;
        lt::make_opaque(x);
    });

    const lt::BenchResult add_chain_unrolled = lt::bench([&] {
        std::uint64_t v = x;
        v = v + 1; lt::make_opaque(v);
        v = v + 1; lt::make_opaque(v);
        v = v + 1; lt::make_opaque(v);
        v = v + 1; lt::make_opaque(v);
        v = v + 1; lt::make_opaque(v);
        v = v + 1; lt::make_opaque(v);
        v = v + 1; lt::make_opaque(v);
        v = v + 1; lt::make_opaque(v);
        x = v;
    });


    // 2. Divide LATENCY: each divide depends on the previous one.
    const lt::BenchResult div_chain = lt::bench([&] {
        x = (x / d) ^ K;
        lt::make_opaque(x);
    });

    // 3. Divide THROUGHPUT: a fresh, opaque input every time, no chain.
    const lt::BenchResult div_indep = lt::bench([&] {
        std::uint64_t v = K;
        lt::make_opaque(v);              // compiler can't hoist v / d out of the loop
        lt::do_not_optimize(v / d);      // result "used", so the divide must happen
    });

    std::printf("\n");
    lt::print("empty (baseline)",          base);
    lt::print("add chain   (add latency)", add_chain);
    lt::print("div chain   (div latency)", div_chain, add_chain.p50_ns);
    lt::print("div indep   (div thruput)", div_indep);

    std::printf("\nDivide latency ≈ div chain - add chain (the XOR costs about one add): %.3f ns\n",
                div_chain.p50_ns - add_chain.p50_ns);

    lt::print("add chain unrolled", lt::per_op(add_chain_unrolled, 8));

    lt::do_not_optimize(x);
    return 0;
}