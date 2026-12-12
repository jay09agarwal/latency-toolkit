# Latency Toolkit

A small C++20 library for measuring code latency in nanoseconds:
a precise timer, percentile reports (p50 / p99 / p99.9 / max), and a benchmark harness.

## Build

```bash
cmake -S . -B build          # configure (once, or after editing CMakeLists.txt)
cmake --build build -j       # compile
ctest --test-dir build       # run tests
./build/examples/read_counter
```

## Roadmap

| # | Exercise | What you learn |
|---|---|---|
| 1 | Read `cntfrq_el0` / `cntvct_el0` with inline asm | Hardware counters, inline asm, timer resolution |
| 2 | `lt::Timer`: ticks → ns, measure the timer's own overhead | Calibration, measurement overhead |
| 3 | Latency recorder: store samples, report percentiles | Why the mean lies; p99, p99.9, max |
| 4 | Fixed-size histogram (no allocation while recording) | Hot-path design, HdrHistogram idea |
| 5 | Benchmark harness: warm-up, `do_not_optimize`, batching ops shorter than one tick | Why benchmarks report 0 ns |
| 6 | Coordinated omission demo + compare with Google Benchmark | Gil Tene's main point, validating your tool |

## Layout

```
include/lt/   library headers (the toolkit itself)
examples/     small programs, one per exercise
bench/        Google Benchmark comparisons
tests/        tests run by ctest
```
