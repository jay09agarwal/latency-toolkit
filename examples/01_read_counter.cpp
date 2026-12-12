// ---------------------------------------------------------------
// Exercise 1: read the ARM hardware counter directly
// ---------------------------------------------------------------
// Two system registers matter:
//   cntfrq_el0 : the counter's frequency in Hz (ticks per second)
//   cntvct_el0 : the current counter value (a 64-bit tick count)
//
// Your job:
//   1. Implement read_cntfrq() and read_cntvct() below.
//   2. Run the program and check the three questions printed at the end.
//
// Hint: one ARM instruction reads a system register:
//         mrs <register>, <system_register>
//       You'll need GCC inline assembly ("extended asm") to use it from C++.
//       Look up: GCC "Extended Asm", output operands, and why `volatile` matters.
// ---------------------------------------------------------------
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <thread>


// TODO: return the counter frequency in Hz
static inline std::uint64_t read_cntfrq() {
    return 0;
}

// TODO: return the current counter value in ticks
static inline std::uint64_t read_cntvct() {
    return 0;
}

int main() {
    const std::uint64_t freq = read_cntfrq();
    std::printf("Counter frequency : %llu Hz\n", (unsigned long long)freq);
    if (freq == 0) {
        std::puts("freq is 0 -> implement read_cntfrq() first");
        return 1;
    }
    std::printf("One tick          : %.3f ns\n", 1e9 / double(freq));

    // Check: sleep ~100 ms and compare the counter with std::chrono.
    const auto     c0 = std::chrono::steady_clock::now();
    const uint64_t t0 = read_cntvct();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    const uint64_t t1 = read_cntvct();
    const auto     c1 = std::chrono::steady_clock::now();

    const double counter_ns = double(t1 - t0) * 1e9 / double(freq);
    const double chrono_ns  = std::chrono::duration<double, std::nano>(c1 - c0).count();
    std::printf("Counter says      : %.0f ns\n", counter_ns);
    std::printf("steady_clock says : %.0f ns\n", chrono_ns);

    // Back-to-back reads: how small a gap can we even see?
    const uint64_t a = read_cntvct();
    const uint64_t b = read_cntvct();
    std::printf("Back-to-back diff : %llu ticks\n", (unsigned long long)(b - a));

    std::puts("\nQuestions to answer:");
    std::puts("  1. Is the frequency what BogoMIPS hinted (24 MHz)?");
    std::puts("  2. Do the counter and steady_clock agree? Why aren't they exactly equal?");
    std::puts("  3. Why is the back-to-back diff usually 0? What does that mean for");
    std::puts("     timing something that takes 5 ns?");
    return 0;
}
