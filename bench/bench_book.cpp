// Per-operation latency benchmark. Usage: bench_book [num_ops]
//
// Caveats you should state in the README when quoting numbers:
//  - steady_clock on Windows ticks in ~100 ns steps (measured here: timer overhead p50 = 100 ns),
//    so per-op samples are quantized and cannot resolve anything faster. For sub-100 ns work,
//    time batches of ops and divide, or read the TSC (__rdtsc) and calibrate it.
//  - Build in Release. Pin to one core and close other apps for stable p99/p99.9.
//  - The workload is synthetic. Real feeds are burstier and more cancel-heavy.
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

#include "../src/order_book.hpp"

using Clock = std::chrono::steady_clock;

static double pct(std::vector<std::int64_t>& v, double p) {
    std::size_t k = static_cast<std::size_t>(p * (v.size() - 1));
    std::nth_element(v.begin(), v.begin() + k, v.end());
    return static_cast<double>(v[k]);
}

int main(int argc, char** argv) {
    const std::size_t n = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1'000'000;

    // Pre-generate the workload so RNG cost is not measured.
    struct Op { bool is_cancel; ob::Order order; ob::OrderId cancel_id; };
    std::vector<Op> ops;
    ops.reserve(n);
    std::mt19937_64 rng(12345);  // fixed seed: runs are comparable
    ob::OrderId next_id = 1;
    for (std::size_t i = 0; i < n; ++i) {
        bool cancel = next_id > 100 && rng() % 100 < 30;  // 30% cancels
        if (cancel) {
            ops.push_back({true, {}, 1 + rng() % (next_id - 1)});
        } else {
            ob::Side s = (rng() & 1) ? ob::Side::Buy : ob::Side::Sell;
            ob::Price p = 10000 + static_cast<ob::Price>(rng() % 101) - 50;  // mid 10000 +/- 50 ticks
            ob::Qty q = 1 + static_cast<ob::Qty>(rng() % 100);
            ops.push_back({false, {next_id++, s, p, q}, 0});
        }
    }

    // Timer overhead baseline.
    std::vector<std::int64_t> base(100000);
    for (auto& b : base) {
        auto t0 = Clock::now();
        auto t1 = Clock::now();
        b = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
    }
    std::printf("timer overhead p50: %.0f ns\n", pct(base, 0.5));

    ob::OrderBook book;
    std::vector<std::int64_t> lat;
    lat.reserve(n);
    std::size_t trades = 0;

    auto wall0 = Clock::now();
    for (const auto& op : ops) {
        auto t0 = Clock::now();
        if (op.is_cancel) {
            book.cancel(op.cancel_id);
        } else {
            trades += book.add(op.order).size();
        }
        auto t1 = Clock::now();
        lat.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
    }
    auto wall1 = Clock::now();

    double secs = std::chrono::duration<double>(wall1 - wall0).count();
    std::printf("ops: %zu  trades: %zu  resting at end: %zu\n", n, trades, book.order_count());
    std::printf("throughput: %.2f M ops/s (includes timer overhead)\n", n / secs / 1e6);
    std::printf("latency ns  p50: %.0f  p99: %.0f  p99.9: %.0f  max: %lld\n",
                pct(lat, 0.50), pct(lat, 0.99), pct(lat, 0.999),
                static_cast<long long>(*std::max_element(lat.begin(), lat.end())));
    return 0;
}
