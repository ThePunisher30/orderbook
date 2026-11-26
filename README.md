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
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure   # or: build/ob_tests
build/bench_book 1000000
```
Sanitizers: `cmake -S . -B build-san -G Ninja -DOB_SANITIZE=ON -DCMAKE_BUILD_TYPE=Debug`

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
- v1 (std::map based): correct on all tests.
- Optimized: single-digit-hundreds of ns per operation at p99, with every change justified by a measurement.
