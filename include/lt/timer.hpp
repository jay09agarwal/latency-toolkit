#pragma once
#include <cstdint>
#include <ctime>
#include <thread>
#include <chrono>
#include <cmath>
#include <cstdio>

namespace lt {

inline std::uint64_t now_ticks() {
    std::uint64_t v;
    asm volatile("isb\n\tmrs %0, cntvct_el0" : "=r"(v) : : "memory");
    return v;
}

inline std::uint64_t counter_hz() {
    std::uint64_t v;
    asm("mrs %0, cntfrq_el0" : "=r"(v));
    return v;
}

inline const double ns_per_tick = 1e9 / (double)counter_hz();

inline double ticks_to_ns(std::uint64_t ticks) {
    double ns = double(ticks) * ns_per_tick;
    return ns;
}

inline std::int64_t raw_now_ns() {
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return std::int64_t(ts.tv_sec) * (1'000'000'000) + ts.tv_nsec;
}

// Returns raw_ns / counter_ns over ~200 ms. Should be ~1.0000.
inline double check_calibration(double tolerance = 0.001){
    const std::int64_t r0 = raw_now_ns();
    const std::uint64_t t0 = now_ticks();
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    const std::uint64_t t1 = now_ticks();
    const std::int64_t r1 = raw_now_ns();

    std::uint64_t elapsed_ticks = t1 - t0;
    std::int64_t raw_el_ns = r1 - r0;
    double counter_ns = ticks_to_ns(elapsed_ticks);

    double ratio = raw_el_ns / counter_ns;

    if (std::fabs(ratio - 1.0) > tolerance) {
        std::fprintf(stderr,
            "lt: WARNING counter calibration off: ratio=%.5f "
            "(counter %.0f ns vs raw %lld ns)\n",
            ratio, counter_ns, (long long)raw_el_ns);
    }

    return ratio;

}  

} // namespace lt