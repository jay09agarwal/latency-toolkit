// examples/04_histogram.cpp
// ---------------------------------------------------------------
// 1. Self-check: every value must land in a bucket whose range contains it.
// 2. Record the SAME samples into Recorder (exact) and Histogram
//    (approximate) and compare the reports.
// ---------------------------------------------------------------
#include "lt/histogram.hpp"
#include "lt/recorder.hpp"
#include "lt/timer.hpp"

#include <cstdint>
#include <cstdio>
#include <unordered_map>

constexpr int kOps = 1'000'000;

// Returns true if every tested value lands in a bucket that contains it.
static bool self_check() {
    using H = lt::Histogram;
    for(std::uint64_t v = 0; v <= 1000000; ++v){
        std::size_t i = H::bucket_index(v);
        if(i >= H::kBuckets or v < H::bucket_lower(i) or v > H::bucket_upper(i)){
            printf("Wrong value for tick %lu = %zu", v, i);
            return false;
        }
    }

    constexpr std::uint64_t kEdgeCases[] = {(1ULL << 40), (1ULL << 63) - 1, (1ULL << 63), UINT64_MAX};

    for (std::uint64_t v : kEdgeCases) { 
        std::size_t i = H::bucket_index(v);
        if(i >= H::kBuckets or v < H::bucket_lower(i) or v > H::bucket_upper(i)){
            printf("Wrong value for tick %lu = %zu", v, i);
            return false;
        }
    }

    return true;
}

int main() {
    if (!self_check()) { std::puts("self-check FAILED"); return 1; }
    std::puts("self-check passed");

    // Show a few buckets so you can see the widths grow
    for (std::uint64_t v : {0ULL, 15ULL, 16ULL, 17ULL, 31ULL, 32ULL, 100ULL, 1000ULL, 100000ULL}) {
        const auto i = lt::Histogram::bucket_index(v);
        std::printf("v=%7llu -> bucket %3zu  [%llu, %llu]\n",
                    (unsigned long long)v, i,
                    (unsigned long long)lt::Histogram::bucket_lower(i),
                    (unsigned long long)lt::Histogram::bucket_upper(i));
    }

    std::printf("\nsizeof(Histogram) = %zu bytes, Recorder buffer = %zu bytes\n\n",
                sizeof(lt::Histogram), sizeof(std::uint64_t) * kOps);

    // Warm-up
    const std::int64_t warm_until = lt::raw_now_ns() + 300'000'000;
    while (lt::raw_now_ns() < warm_until) { }

    lt::Recorder  rec(kOps);
    lt::Histogram hist;

    std::unordered_map<std::uint64_t, std::uint64_t> m;
    for(int i = 0; i < kOps; ++i){
        std::uint64_t key = i * 2654435761ULL;
        std::uint64_t t0 = lt::now_ticks();
        m.emplace(key, i);
        std::uint64_t t1 = lt::now_ticks();
        rec.record(t1 - t0);
        hist.record(t1 - t0);
    }

    rec.report("Recorder  (exact)");
    hist.report("Histogram (approx)");
    std::printf("\nmap size: %zu\n", m.size());
    return 0;
}