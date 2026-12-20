#pragma once
#include "lt/timer.hpp"

#include <array>
#include <bit>     
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <cmath>
#include <algorithm>

namespace lt {

class Histogram {
public:
    static constexpr unsigned    kSubBits = 4;
    static constexpr std::size_t kSub     = std::size_t(1) << kSubBits;   // 16
    // groups: 0 (values 0..15) plus one per top-bit position 4..63 → 61 groups
    static constexpr std::size_t kBuckets = (64 - kSubBits + 1) * kSub;  // 976


    // Which bucket does value v go into?
    static constexpr std::size_t bucket_index(std::uint64_t v) {
        if(v < kSub){
            return v;
        }

        unsigned e = std::bit_width(v) - 1;
        unsigned shift = e - kSubBits;
        unsigned sub = (v >> shift) & (kSub - 1);
        unsigned group = e - kSubBits + 1;
        return group * kSub + sub;
    }

    // Smallest value that lands in bucket i.
    static constexpr std::uint64_t bucket_lower(std::size_t i) {
        if(i < kSub){
            return i;
        }

        unsigned group = i >> kSubBits;
        unsigned sub = i & (kSub - 1);
        return (kSub + sub) << (group - 1);
    }

    // Largest value that lands in bucket i.
    static constexpr std::uint64_t bucket_upper(std::size_t i) {
        if(i == kBuckets - 1) return UINT64_MAX;
        return bucket_lower(i + 1) - 1;
    }

    // ---- recording (HOT PATH) ----

    void record(std::uint64_t ticks) {
        counts_[bucket_index(ticks)]++;
        count_++;
        min_ = std::min(min_, ticks);
        max_ = std::max(max_, ticks);
        sum_ += ticks;
        
    }

    void reset() { counts_.fill(0); count_ = 0; sum_ = 0; min_ = kNoMin; max_ = 0; }

    std::uint64_t count() const { return count_; }

    // ---- reporting (COLD PATH) ----

    // Value (in ticks) at percentile p, reported as the UPPER edge of the
    // bucket that contains it (never under-reports a latency).
    std::uint64_t value_at_percentile(double p) const;

    void report(const char* name) const;  

private:
    static constexpr std::uint64_t kNoMin = std::numeric_limits<std::uint64_t>::max();

    std::array<std::uint64_t, kBuckets> counts_{};   // {} = all zeros
    std::uint64_t count_ = 0;
    std::uint64_t sum_   = 0;
    std::uint64_t min_   = kNoMin;
    std::uint64_t max_   = 0;
};

inline std::uint64_t Histogram::value_at_percentile(double p) const {

    std::uint64_t rank = std::ceil(p / 100 * count_);
    if(rank < 1) rank = 1;
    if(rank > count_) rank = count_;


    std::uint64_t total = 0;
    for(size_t i = 0; i < kBuckets; ++i){
        total += counts_[i];
        if(total >= rank){
            return std::min(bucket_upper(i), max_);
        }
    }

    return max_;

}

inline void Histogram::report(const char* name) const {
    if (count_ == 0) { std::printf("%s: no samples\n", name); return; }

    double mean_ticks = double(sum_) / count_;
    double mean_ns = mean_ticks * ns_per_tick;

    std::printf("%-24s n=%lu  min %6.0f p50 %6.0f  p90 %6.0f  p99 %6.0f p99.9 %7.0f p99.99 %7.0f p99.999 %7.0f max %8.0f  mean %7.1f (ns)\n", name, count_, ticks_to_ns(min_), ticks_to_ns(value_at_percentile(50.0)), ticks_to_ns(value_at_percentile(90.0)), ticks_to_ns(value_at_percentile(99.0)), ticks_to_ns(value_at_percentile(99.9)), ticks_to_ns(value_at_percentile(99.99)), ticks_to_ns(value_at_percentile(99.999)), ticks_to_ns(max_), mean_ns);

}

} // namespace lt