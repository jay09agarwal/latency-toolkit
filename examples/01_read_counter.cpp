#include <chrono>
#include <cstdint>
#include <cstdio>
#include <thread>

#include <ctime>
static double raw_ns() {
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);   // same counter, no NTP adjustment
    return ts.tv_sec * 1e9 + ts.tv_nsec;
}

static inline std::uint64_t read_cntfrq()
{
    std::uint64_t v;
    asm("mrs %0, cntfrq_el0" : "=r"(v));
    return v;
}

static inline std::uint64_t read_cntvct()
{
    std::uint64_t v;
    asm volatile("isb\n\tmrs %0, cntvct_el0" : "=r"(v) : : "memory");
    return v;
}

int main()
{
    const std::uint64_t freq = read_cntfrq();
    std::printf("Counter frequency : %llu Hz\n", (unsigned long long)freq);
    if (freq == 0)
    {
        std::puts("freq is 0 -> implement read_cntfrq() first");
        return 1;
    }
    std::printf("One tick          : %.3f ns\n", 1e9 / double(freq));

        // Check: sleep ~100 ms and compare three clocks.
    const auto     c0 = std::chrono::steady_clock::now();
    const double   r0 = raw_ns();
    const uint64_t t0 = read_cntvct();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    const uint64_t t1 = read_cntvct();
    const double   r1 = raw_ns();
    const auto     c1 = std::chrono::steady_clock::now();

    const double counter_ns = double(t1 - t0) * 1e9 / double(freq);
    const double raw_el_ns  = r1 - r0;
    const double chrono_ns  = std::chrono::duration<double, std::nano>(c1 - c0).count();

    std::printf("Counter says      : %.0f ns\n", counter_ns);
    std::printf("MONOTONIC_RAW says: %.0f ns\n", raw_el_ns);
    std::printf("steady_clock says : %.0f ns\n", chrono_ns);
    std::printf("raw    / counter  : %.5f\n", raw_el_ns / counter_ns);
    std::printf("steady / counter  : %.5f\n", chrono_ns / counter_ns);

    // Back-to-back reads: how small a gap can we even see?
    const uint64_t a = read_cntvct();
    const uint64_t b = read_cntvct();
    std::printf("Back-to-back diff : %llu ticks\n", (unsigned long long)(b - a));
    
    return 0;
}
