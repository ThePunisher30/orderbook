# orderbook

A limit order book and matching engine in C++20, with price-time priority.
Built to learn how exchanges and trading systems work, and to measure what makes them fast.

## Status
| Feature | State |
|---|---|
| Add / rest orders | not started |
| Price-time matching | not started |
| Cancel | not started |
| Modify | not started |
| Randomized tests vs naive reference | not started |
| Benchmarks | harness ready, no results yet |
| ITCH feed replay | planned |

## Build and test
With CMake:
```
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=g++
cmake --build build
ctest --test-dir build --output-on-failure   # or: build/ob_tests
build/bench_book 1000000
```
Sanitizers: `cmake -S . -B build-san -G Ninja -DOB_SANITIZE=ON -DCMAKE_BUILD_TYPE=Debug  -DCMAKE_CXX_COMPILER=g++`

Without CMake (MSYS2 UCRT64):
```
g++ -std=c++20 -O2 -Wall -Wextra -Isrc src/order_book.cpp tests/test_main.cpp tests/test_order_book.cpp -o ob_tests && ./ob_tests
g++ -std=c++20 -O2 -Isrc src/order_book.cpp bench/bench_book.cpp -o bench_book && ./bench_book
```

## Semantics
- Integer tick prices. Unique order ids.
- Better price first, then earlier arrival.
- Trades execute at the resting order's price.
- Remainders rest. Reducing quantity keeps queue position, increasing it loses it.

## Design
_Fill in after docs/BRIEF.md: container choices and why._

## Results
_Machine, compiler, flags, then a table of p50 / p99 / p99.9 and throughput per version._

| Version | p50 (ns) | p99 (ns) | p99.9 (ns) | Mops/s | Change |
|---|---|---|---|---|---|
| | | | | | |

## Goals

### Correctness
- All tests pass (phases A-D: resting, matching, cancel, modify).
- A randomized differential test against a simple naive reference book agrees on every trade and every
  book state, over at least 1M operations and several seeds.
- Clean under AddressSanitizer.

### Performance targets
These are hypotheses, written before measuring. They are not edited after the fact; measured results go in
the Results table.

**Conditions:** Release build (`-O2`), single thread, Windows 11 laptop with g++ (MSYS2 UCRT64), other apps
closed. Workload is `bench/bench_book.cpp`: 1M operations, 30% cancels, about 100 price levels
(10000 +/- 50 ticks), quantities 1-100, fixed seed.

**Timing caveat:** `steady_clock` ticks in about 100 ns steps here and one call costs about 35 ns, so per-operation
percentiles are quantised and include timer overhead. Throughput is measured over the whole run. For anything
below about 200 ns per operation, time batches of operations and divide, or calibrate a cycle counter.

| Version | p50 | p99 | p99.9 | Throughput |
|---|---|---|---|---|
| v1 (std::map levels, std::list queues, unordered_map id table) | <= 500 ns | <= 3 us | <= 20 us | >= 1.5 M ops/s |
| Optimized (stretch) | <= 200 ns | <= 1 us | <= 5 us | >= 4 M ops/s |

**Why these numbers (see docs/COSTS.md):**
- v1 p50: my per-operation estimates are about 110-400 ns (add 150-350, cancel 110-230, match 130-400), plus
  about 70 ns of timer overhead in the benchmark. 500 ns leaves a margin for estimation error.
- v1 tail: the tail is expected to be 3-10x the median, caused by id-table rehashing and cache misses on a large
  book, so p99 is 3 us and p99.9 is 20 us.
- v1 throughput: 1 / 500 ns is 2 M ops/s, and the mean sits above the median, so 1.5 M ops/s.
- Optimized: each change removes a cost measured in COSTS.md. A pool allocator for order nodes removes about
  30-60 ns of allocation and free per order. Reserving the id table removes rehash spikes from the tail. An array
  of price levels indexed by tick offset replaces the roughly 26 ns map lookup. A contiguous queue per level
  replaces linked-list node hops.

**Rules:**
- Every optimisation needs a before and after measurement in the Results table.
- If a target is missed, record the measured value and the reason. The target stays as written.

### Not goals (for now)
Multi-threading, network protocols, and replaying exchange feeds. These come later, once the single-threaded
book is correct and measured.
