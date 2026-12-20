#pragma once
#include "lt/timer.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace lt {


template <typename T>
inline void do_not_optimize(const T& value) {
    asm volatile("" : : "r"(value) : "memory");
}

template <typename T>
inline void make_opaque(T& value) {
    asm volatile("" : "+r"(value));
}

inline void warm_up(std::int64_t ms = 300) {
    const std::int64_t until = raw_now_ns() + ms * 1'000'000;
    while (raw_now_ns() < until) { }
}

struct BenchOptions {
    std::uint64_t target_ticks = 240;    // each sample >= 240 ticks (= 10 µs) → ≤ 0.4% quantization
    std::size_t   samples      = 1000;   // number of batches to collect
    std::uint64_t max_batch    = std::uint64_t(1) << 30;   // safety cap
};

struct BenchResult {
    std::uint64_t batch  = 0;   // ops per sample
    double        min_ns = 0;   // per op
    double        p50_ns = 0;   // per op
    double        p99_ns = 0;   // per op
    double        mean_ns = 0;     // per op
};

// If each op() call does `n` operations, report per single operation.
inline BenchResult per_op(BenchResult r, int n) {
    r.min_ns /= n;
    r.p50_ns /= n;
    r.p99_ns /= n;
    r.mean_ns /= n;
    return r;          // r.batch is unchanged: it still counts op() calls
}

namespace detail {

template <typename Op>
std::uint64_t time_batch(Op& op, std::uint64_t batch) {
    const std::uint64_t t0 = now_ticks();
    for (std::uint64_t k = 0; k < batch; ++k) {
        op();
        asm volatile("");
    }
    return now_ticks() - t0;
}
} // namespace detail

template <typename Op>
BenchResult bench(Op op, BenchOptions opt = {}) {
    BenchResult r;

    auto measure = [&](std::uint64_t b) {
        std::uint64_t best = detail::time_batch(op, b);
        for (int k = 0; k < 2; ++k) best = std::min(best, detail::time_batch(op, b));
        return best;  
    };
    std::uint64_t batch = 1;
    while(batch < opt.max_batch and measure(batch) < opt.target_ticks){
        batch *= 2;
    }

    r.batch = batch;
    double sum = 0;
    std::vector<std::uint64_t> s(opt.samples);
    for(std::size_t i = 0; i < opt.samples; ++i){
        s[i] = detail::time_batch(op, batch);
        sum += ticks_to_ns(s[i]) / batch;
    }

    std::sort(s.begin(), s.end());
    r.min_ns = ticks_to_ns(s.front()) / batch;
    r.p50_ns = ticks_to_ns(s[s.size() / 2]) / batch;
    r.p99_ns = ticks_to_ns(s[s.size() * 99 / 100]) / batch;
    r.mean_ns = sum / s.size();
    return r;
}

inline void print(const char* name, const BenchResult& r, double baseline_ns = 0.0) {
    std::printf("%-30s batch=%-9llu min %7.3f  p50 %7.3f  p99 %7.3f  mean %7.3f",
                name,
                (unsigned long long)r.batch,
                r.min_ns,
                r.p50_ns,
                r.p99_ns,
                r.mean_ns
            );

    if(baseline_ns != 0.0){
        printf(" | p50 - ref %7.3f  (ns/op)", r.p50_ns - baseline_ns);
    }

    printf("\n");
}

} // namespace lt