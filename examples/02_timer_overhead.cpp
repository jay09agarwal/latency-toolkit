// examples/02_timer_overhead.cpp
// ---------------------------------------------------------------
// Exercise 2: how expensive is reading the clock?
// ---------------------------------------------------------------
// One read is far shorter than one tick (41.7 ns), so we can't time a single
// read. Instead: do N reads in a loop, time the whole loop, divide by N.
//
// We compare:
//   0. baseline             loop + 1 trivial instruction (the loop's own cost)
//   A. lt::now_ticks()      isb + mrs cntvct_el0
//   B. now_ticks_no_isb()   mrs cntvct_el0 only
//   C. lt::raw_now_ns()     clock_gettime(CLOCK_MONOTONIC_RAW) via vDSO
//
// True cost of one read ≈ (its ns/read) − (baseline ns/read)
// ---------------------------------------------------------------
#include "lt/timer.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>

// Forces `value` to be computed, but emits no instruction.
// Empty asm + register input + volatile = "the compiler must produce this
// value and can't delete this statement", at zero run-time cost.
template <typename T>
static inline void do_not_optimize(const T& value) {
    asm volatile("" : : "r"(value) : "memory");
}

// Variant B: same as lt::now_ticks() but without the isb barrier.
static inline std::uint64_t now_ticks_no_isb() {
    std::uint64_t v;
    asm volatile("mrs %0, cntvct_el0" : "=r"(v) : : "memory");
    return v;
}

// Baseline: one trivial instruction (v = 0). `volatile` stops the compiler
// from folding the whole loop away at compile time.
static inline std::uint64_t baseline_read() {
    std::uint64_t v;
    asm volatile("mov %0, xzr" : "=r"(v));
    return v;
}

constexpr int kReadsPerTrial = 1'000'000;
constexpr int kTrials        = 7;

// Runs `read_fn` kReadsPerTrial times; returns ns per read for one trial.
template <typename ReadFn>
static double one_trial(ReadFn read_fn) {

    auto start = lt::raw_now_ns();
    for(int i = 0; i < kReadsPerTrial; ++i){
        do_not_optimize(read_fn());
    }
    auto end = lt::raw_now_ns();
    return (end - start) / double(kReadsPerTrial); 
}

// Runs several trials; returns the minimum ns/read and prints min and median.
template <typename ReadFn>
static double measure(const char* name, ReadFn read_fn) {
    one_trial(read_fn);   // warm-up: code into cache, CPU clocked up

    double results[kTrials];
    for (int i = 0; i < kTrials; ++i) results[i] = one_trial(read_fn);

    std::sort(results , results + kTrials);
    std::printf("%-22s min %7.2f ns   median %7.2f ns\n", name, results[0], results[kTrials / 2]);
    return results[0];
}

int main() {
    std::printf("Counter frequency : %llu Hz (%.3f ns/tick)\n",
                (unsigned long long)lt::counter_hz(), lt::ns_per_tick);

    const double ratio = lt::check_calibration();
    std::printf("Calibration ratio : %.5f (raw / counter, want ~1.00000)\n\n", ratio);

    const double base_first   = measure("baseline (loop only)", [] { return baseline_read(); });
    const double isb    = measure("now_ticks (isb+mrs)",  [] { return lt::now_ticks(); });
    const double no_isb = measure("now_ticks_no_isb",     [] { return now_ticks_no_isb(); });
    const double raw    = measure("raw_now_ns (vDSO)",    [] { return lt::raw_now_ns(); });
    const double base_last   = measure("baseline (loop only)", [] { return baseline_read(); });

    const double base = std::min(base_first, base_last);

    std::printf("\nMinus baseline (true cost per read):\n");
    std::printf("  now_ticks (isb+mrs) : %7.2f ns\n", isb    - base);
    std::printf("  now_ticks_no_isb    : %7.2f ns\n", no_isb - base);
    std::printf("  raw_now_ns (vDSO)   : %7.2f ns\n", raw    - base);
    return 0;
}