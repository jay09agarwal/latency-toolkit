#include "lt/bench.hpp"    
#include "lt/histogram.hpp"
#include "lt/timer.hpp"

#include <cstdint>
#include <cstdio>
#include <cmath>

constexpr std::uint64_t kRequests   = 200'000;    // 200k × 10 µs = 2 s of schedule
constexpr double        kPeriodNs   = 10'000;     // a request is due every 10 µs
constexpr double        kServiceNs  = 1'000;      // normal request: 1 µs of work
constexpr double        kStallNs    = 2'000'000;  // a stall: 2 ms
constexpr std::uint64_t kStallEvery = 10'000;     // one stall per 10,000 requests

static std::uint64_t ns_to_ticks(double ns) {
    return std::uint64_t(std::llround(ns / lt::ns_per_tick));
}

// Busy-wait until the counter reaches `deadline` (ticks). Returns at once if already past it.
static void spin_until(std::uint64_t deadline) {
    while (lt::now_ticks() < deadline) { }
}

// The "service": normally kServiceNs of work, but every kStallEvery-th request stalls. 
static void serve(std::uint64_t i) {
    const double ns = (i % kStallEvery == kStallEvery - 1) ? kStallNs : kServiceNs;
    spin_until(lt::now_ticks() + ns_to_ticks(ns));
}

int main() {
    std::printf("Calibration ratio: %.5f\n", lt::check_calibration());
    lt::warm_up();

    const std::uint64_t period = ns_to_ticks(kPeriodNs);
    lt::Histogram naive;
    lt::Histogram corrected;

    const std::uint64_t t_start = lt::now_ticks();
    for (std::uint64_t i = 0; i < kRequests; ++i) {
        std::uint64_t intended = t_start + i * period;
        spin_until(intended);
        std::uint64_t actual = lt::now_ticks();
        serve(i);
        std::uint64_t end = lt::now_ticks();
        naive.record(end - actual);
        corrected.record(end - intended);
    }

    std::printf("\n");
    naive.report("naive (from actual)");
    corrected.report("corrected (from due)");
    return 0;
}