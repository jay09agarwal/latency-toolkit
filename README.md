# latency-toolkit

A small, header-only C++20 library for measuring latency at nanosecond scale: reading the CPU's hardware counter directly, recording per-operation latencies, reporting the full distribution (not just the average), and benchmarking operations that are shorter than one timer tick.

It's the first piece of a larger project: a mini low-latency trading system (lock-free queue, NASDAQ ITCH feed handler, order book, pre-trade risk checks), where every stage will be measured with this toolkit.

> **Platform:** AArch64 Linux. Developed and measured in an Ubuntu VM on an Apple Silicon Mac. All numbers below come from that setup; see [Limitations](#limitations).

---

## Why build this?

Measuring latency well is harder than it looks. Most of the mistakes are silent: you get a number, it looks reasonable, and it's wrong. This toolkit was built to understand and avoid them:

- **The OS clock can lie.** `std::chrono::steady_clock` can be sped up or slowed down by NTP. This toolkit reads the hardware counter directly.
- **The average hides the problems.** A data structure can have a great mean and still occasionally take milliseconds. The toolkit reports p50 through p99.999 and the maximum.
- **Short operations are below the timer's resolution.** The ARM counter here ticks every 41.7 ns. The benchmark harness batches operations to measure things that take less than 1 ns.
- **The measurement loop can hide stalls.** "Coordinated omission" makes a load test report a 1 µs p99 when clients actually saw 1 ms. The toolkit demonstrates it and the fix.

---

## What's inside

### Library (`include/lt/`)

| Header | What it provides |
|---|---|
| `timer.hpp` | `now_ticks()`: reads `cntvct_el0` with `isb` + `mrs` (ordered, ~8.5 ns). `counter_hz()`, `ticks_to_ns()`, `raw_now_ns()` (`CLOCK_MONOTONIC_RAW`), and `check_calibration()`, which verifies the counter against the kernel's unadjusted clock |
| `recorder.hpp` | `Recorder`: stores one sample per operation in a pre-allocated, pre-touched buffer (no allocation or page faults while recording) and reports min / p50 / p90 / p99 / p99.9 / p99.99 / p99.999 / max / mean |
| `histogram.hpp` | `Histogram`: fixed-size (7.8 KB) log-linear histogram, HdrHistogram-style. Covers the full `uint64_t` range with < 6.25% relative error, O(1) recording, constant memory however many samples you record |
| `bench.hpp` | `bench(op)`: micro-benchmark harness. Picks a batch size automatically so each sample spans ≥ 10 µs, warms up the CPU, collects 1,000 samples and reports min / p50 / p99 / mean per operation. Includes `do_not_optimize()` and `make_opaque()` to stop the compiler deleting or precomputing the work being measured |

### Examples (`examples/`)

Each one is a self-contained experiment:

| Program | What it shows |
|---|---|
| `01_read_counter` | Reading the counter frequency and value; comparing the counter with `steady_clock`; the 41.7 ns resolution limit |
| `02_timer_overhead` | The cost of a timer read: `isb`+`mrs` vs plain `mrs` vs `clock_gettime`, with an empty-loop baseline |
| `03_percentiles` | 1M `unordered_map` inserts: why the mean hides rehash spikes, and what `reserve()` really fixes |
| `04_histogram` | The histogram's self-check, plus the same samples recorded by `Recorder` (exact) and `Histogram` (approximate) side by side |
| `05_bench` | Add and integer-divide **latency** (dependency chains) vs **throughput** (independent operations), measured with the harness |
| `06_coordinated_omission` | The same run measured two ways: from each request's actual start vs its scheduled start |

### Cross-check (`bench/bm_compare.cpp`)

The operations from `05_bench`, measured with [Google Benchmark](https://github.com/google/benchmark) using identical operation code, so only the measuring tool differs.

---

## Key results

Apple Silicon (ARM64) Linux VM; 1 CPU cycle ≈ 0.23–0.25 ns at full speed.

**Instruction costs** (`05_bench`):

| Measurement | Result |
|---|---|
| 64-bit add, latency | 1 cycle |
| 64-bit divide, latency | ≈ 9 cycles (≈ 2.0–2.3 ns) |
| 64-bit divide, throughput | a new divide every ≈ 2 cycles, so ≈ 4–5 in flight per core |

**Validation against Google Benchmark** (same session, same operations):

| Operation | `lt::bench` p50 | Google Benchmark | Difference |
|---|---|---|---|
| empty loop | 0.250 ns | 0.249 ns | −0.4% |
| add (dependent) | 0.251 ns | 0.251 ns | 0% |
| divide (dependent) | 2.513 ns | 2.52 ns | +0.3% |
| divide (independent) | 0.502 ns | 0.511 ns | +1.8% |

**Coordinated omission** (`06_coordinated_omission`): requests every 10 µs, 1 µs of work each, and a 2 ms stall once every 10,000 requests:

| | p50 | p99 | p99.9 | mean |
|---|---|---|---|---|
| measured from actual start (typical load tester) | 1.04 µs | **1.08 µs** | 12.6 µs | 1.27 µs |
| measured from scheduled start (what clients saw) | 1.04 µs | **1,109 µs** | 1,963 µs | 22.9 µs |

Same run, same requests: p99 differs by about **1,000×**. Each stall delays ~222 queued requests, but a typical load loop records only one of them.

**Tail latency** (`03_percentiles`, 1M `unordered_map` inserts):

| | p99.9 | max | mean |
|---|---|---|---|
| without `reserve()` | 125 ns | **~3 ms** (one rehash) | ~30 ns |
| with `reserve()` | ~170 ns | **~30–290 µs** | ~27 ns |

Judged by the mean, `reserve()` looks like a ~10% improvement. Judged by the maximum, it's ~100×.

---

## Things this project ran into

- **`steady_clock` was 8.3% off.** After the host machine slept, the VM's clock fell behind and the NTP daemon (chrony) sped up `CLOCK_MONOTONIC` by its maximum rate, 1/12. Everything timed with `steady_clock` (including Google Benchmark's wall-clock column) read 8.3% too long. The hardware counter was unaffected, which is why the toolkit uses it.
- **Overlapping costs don't add up.** Subtracting an empty-loop baseline is only valid when the work can't overlap with the loop. On an out-of-order core the loop often runs *alongside* the operation (total = max, not sum). Comparing two benchmarks that differ in one thing (divide chain − add chain) is more reliable.
- **An unrolled benchmark measured 5× too slow.** The assembly showed the chain variable being loaded and stored on every step, because the compiler couldn't prove a write didn't alias the pointer used to reach it. Copying it into a local at the start and writing it back at the end fixed it. Lesson: when a number looks impossible, read the assembly.
- **The CPU's clock speed changes.** The same benchmarks ran ≈2× slower in nanoseconds in a different session (power/thermal state), but the cycle counts were identical. Compare results from the same session, or in cycles.

---

## Build and run

**Requirements:** AArch64 Linux, a C++20 compiler (tested with g++ 15), CMake ≥ 3.20. Optional: Google Benchmark (for `bench/`).

```bash
cmake -S . -B build              # RelWithDebInfo (-O2 -g) by default
cmake --build build -j

./build/examples/05_bench
./build/examples/06_coordinated_omission
./build/bench/bm_compare --benchmark_repetitions=5 --benchmark_report_aggregates_only=true   # if Google Benchmark is installed
```

**Before measuring on a laptop or VM:**
- run `chronyc tracking`; if the clock is behind, `sudo chronyc makestep`
- plug in, and turn off Low Power Mode
- compare results only within one session

### Using the library

It's header-only. Add `include/` to your include path, or link the `lt` CMake target:

```cpp
#include "lt/bench.hpp"
#include "lt/histogram.hpp"

// Typical cost of a short operation
auto r = lt::bench([&] { lt::do_not_optimize(my_function()); });
lt::print("my_function", r);

// Per-operation latency distribution
lt::Histogram h;
for (...) {
    const auto t0 = lt::now_ticks();
    handle(msg);
    h.record(lt::now_ticks() - t0);
}
h.report("handle()");
```

---

## Limitations

- **ARM64 only.** The timer uses `cntvct_el0`. An x86 port would use `rdtsc`/`rdtscp` (planned).
- **Timer resolution is 41.7 ns** (24 MHz counter). Single operations shorter than that can only be measured in batches.
- **Measured in a VM on a laptop**, so there's interrupt and scheduling noise (the maximum between two back-to-back timer reads reached tens of µs), and the CPU frequency isn't fixed. Relative comparisons are reliable; absolute numbers should come from dedicated hardware.
- No hardware performance counters (cache misses, instructions) inside the VM.

## Roadmap

- x86-64 support (`rdtsc`, invariant TSC calibration)
- Unit tests for the histogram index math and the counter calibration
- Use the toolkit to measure the next project: a single-producer/single-consumer lock-free queue