#pragma once
#include "lt/timer.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace lt {

class Recorder {
public:
    // Allocates AND writes all `capacity` slots up front.
    explicit Recorder(std::size_t capacity) : samples_(capacity) {}

    // HOT PATH: store one measurement in ticks.
    void record(std::uint64_t ticks) {
        if(n_ < samples_.size()){
            samples_[n_] = ticks;
            n_++;
        }else{
            dropped_++;
        }
    }

    std::size_t count()   const { return n_; }
    std::size_t dropped() const { return dropped_; }
    void        reset()         { n_ = 0; dropped_ = 0; }

    // COLD PATH: print stats in ns.
    void report(const char* name) const;

private:
    // Nearest-rank percentile of an already-sorted vector, p in [0, 100].
    static std::uint64_t percentile(const std::vector<std::uint64_t>& sorted, double p);

    std::vector<std::uint64_t> samples_;
    std::size_t n_       = 0;   // how many slots are filled
    std::size_t dropped_ = 0;   // records that didn't fit
};

inline std::uint64_t Recorder::percentile(const std::vector<std::uint64_t>& sorted, double p) {

    std::size_t N = sorted.size();
    std::size_t rank = std::ceil(p / 100 * N);
    if(rank < 1) rank = 1;
    if(rank > N) rank = N;
    return sorted[rank - 1];

}

inline void Recorder::report(const char* name) const {
    if (n_ == 0) { std::printf("%s: no samples\n", name); return; }

    std::vector<std::uint64_t> samples(samples_.begin(), samples_.begin() + n_);
    double sum = 0;
    for(std::uint64_t tick : samples){
        sum += double(tick);
    }

    double mean_ticks = sum / n_;
    double mean_ns = mean_ticks * ns_per_tick;

    std::sort(samples.begin(), samples.end());

    std::printf("%-24s n=%zu  min %6.0f  p50 %6.0f  p90 %6.0f  p99 %6.0f p99.9 %7.0f p99.99 %7.0f p99.999 %7.0f max %8.0f  mean %7.1f  (ns)\n", name, n_, ticks_to_ns(samples.front()), ticks_to_ns(percentile(samples, 50.0)), ticks_to_ns(percentile(samples, 90.0)), ticks_to_ns(percentile(samples, 99.0)), ticks_to_ns(percentile(samples, 99.9)), ticks_to_ns(percentile(samples, 99.99)), ticks_to_ns(percentile(samples, 99.999)), ticks_to_ns(samples.back()), mean_ns);

    if (dropped_ > 0)
        std::printf("  WARNING: %zu samples dropped (recorder full)\n", dropped_);


}

} // namespace lt