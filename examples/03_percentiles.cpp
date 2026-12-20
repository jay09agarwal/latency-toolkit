// examples/03_percentiles.cpp
// ---------------------------------------------------------------
// Time 1,000,000 individual operations and look at the distribution.
//   1. empty     : two timer reads with nothing between (= our overhead)
//   2. map insert: std::unordered_map::emplace (usually fast, sometimes
//                  the table grows and rehashes everything → huge spike)
// ---------------------------------------------------------------
#include "lt/recorder.hpp"
#include "lt/timer.hpp"

#include <cstdint>
#include <cstdio>
#include <unordered_map>

constexpr int kOps = 1'000'000;

int main() {
    std::printf("Calibration ratio: %.5f\n", lt::check_calibration());

    // Warm-up: keep the CPU busy ~300 ms so it reaches full speed.
    const std::int64_t warm_until = lt::raw_now_ns() + 300'000'000;
    while (lt::raw_now_ns() < warm_until) { }

    lt::Recorder empty(kOps);
    lt::Recorder inserts(kOps);

    lt::Recorder early(kOps), late(kOps);



    for(int i = 0; i < kOps; ++i){
        std::uint64_t t0 = lt::now_ticks();
        std::uint64_t t1 = lt::now_ticks();
        empty.record(t1 - t0);
    }

    
    std::unordered_map<std::uint64_t, std::uint64_t> m;
    m.reserve(kOps);   // allocate all the buckets up front → no rehash during inserts

    for(int i = 0; i < kOps; ++i){
        std::uint64_t key = i * 2654435761ULL;
        std::uint64_t t0 = lt::now_ticks();
        m.emplace(key, i);
        std::uint64_t t1 = lt::now_ticks();
        inserts.record(t1 - t0);
        (i < kOps / 2 ? early : late).record(t1 - t0);
    }


    std::printf("\n");
    empty.report("empty (timer overhead)");
    inserts.report("unordered_map emplace");
    early.report("early");
    late.report("late");
    std::printf("\nmap size: %zu (stops the compiler deleting the inserts)\n", m.size());
    return 0;
}