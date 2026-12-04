# Cost model

Rough costs of the operations an order book is built from. They are used to estimate
latency targets before measuring, and to explain where time goes afterwards.

## Method
- Source: `bench_costs.cpp` (kept alongside the timing exercise). Built with `g++ -O2 -std=c++20`.
- Machine: Windows 11 laptop, MSYS2 UCRT64 g++. One run, other apps open. Treat every number
  as an order of magnitude, not a precise result.
- Every test times a batch of operations and divides, because `steady_clock` ticks in about
  100 ns steps on this machine. Results are consumed so the compiler cannot delete the work.
- Figures below are the median ns per operation from the run.

## Memory hierarchy (dependent loads, one cache line per node)
| Working set | Typical textbook cost | Measured |
|---|---|---|
| 16 KB (L1) | about 1 ns | 1.9 ns |
| 128 KB (L2) | 3-5 ns | 5.2 ns |
| 1 MB | L2/L3 | 6.6 ns |
| 8 MB (L3 or beyond) | 10-40 ns | 46.6 ns |
| 64 MB (RAM) | 60-100 ns | 113 ns |
| 256 MB (RAM) | 60-100 ns | 196 ns |

## Allocation and containers
| Operation | Typical cost | Measured |
|---|---|---|
| `new` + `delete` pair, back to back (32 B) | 35-90 ns | 30.4 ns |
| `new` 1M objects then `delete` 1M (per pair) | 35-90 ns | 59.3 ns |
| `vector::push_back`, reserved | 1-3 ns | 1.7 ns |
| `vector::push_back`, no reserve (with growth) | 2-10 ns | 4.6 ns |
| `unordered_map` find, 1,000 entries | 10-30 ns | 9.9 ns |
| `unordered_map` find, 100,000 entries | 20-60 ns | 18.5 ns |
| `unordered_map` find, 1,000,000 entries | 40-100 ns | 41.1 ns |
| `std::map` find, 100 entries | 15-50 ns | 25.9 ns |
| `std::map` find, 10,000 entries | 50-150 ns | 82.6 ns |
| `std::map` find, 1,000,000 entries | 100-300+ ns | 871 ns |
| `unordered_map` insert 1M, reserved | 40-100 ns | 192 ns |
| `unordered_map` insert 1M, no reserve | 100-300 ns | 322 ns |
| `std::map` insert 1M | 200-1000 ns | 868 ns |

## System
| Operation | Typical cost | Measured |
|---|---|---|
| `steady_clock::now()` | 20-100 ns | 34.6 ns |
| mutex lock + unlock, uncontended | 15-30 ns | 15.1 ns |

Not measured here (typical figures only): branch mispredict 5-10 ns, atomic increment
5-20 ns uncontended, system call 100 ns-1 us, context switch 1-10 us, page fault 0.1-several us.

## Order of magnitude rules
- A cache miss to RAM costs 50-100x a cache hit.
- A heap allocation costs about as much as a cache miss to L3 or RAM.
- A lookup in a tree that does not fit in cache pays one dependent cache miss per level.

## Observations

**Why `std::map` goes from 26 ns (100 entries) to 871 ns (1,000,000 entries).** A lookup
walks one node per tree level, and each hop depends on the previous one. With 100 entries
that is about 7 hops over roughly 6 KB of nodes, all in L1, so about 7 x 3 ns plus
comparisons, close to the measured 26 ns. With 1M entries it is about 20 hops over roughly
64 MB of nodes (about 64 bytes each). The top of the tree is touched by every lookup and stays
in cache, but the bottom levels hold most of the nodes (the last three levels hold 7/8 of
them) and do not fit in any cache. Rough sum for 1M entries: levels 1-14 are in L1/L2 at
about 30 + 26 ns; levels 15-17 are in L3 at about 60-140 ns; levels 18-20 are in RAM at about
340-590 ns. That gives about 500-800 ns, matching the measured 871 ns to within a factor of
about 1.5. The remainder is plausibly branch mispredictions (left or right is unpredictable)
and TLB misses on a 64 MB working set; neither was measured here. The same method predicts
the 10,000-entry row: 640 KB of nodes fits in L2 (about 6 ns per hop) and 13-14 hops
give about 82 ns, which is what was measured.

**An `unordered_map` does not pay per level.** A lookup hashes the key and touches a bucket
and a node: one or two dependent loads whatever the size. Measured 41 ns at 1M entries
versus 871 ns for `std::map`, about 20 times faster.

**Price levels: `std::map`.** The benchmark workload uses about 100 distinct prices, so each
side's map is tiny (about 6 KB) and stays in L1, which is the cheap 26 ns row. The book also
needs prices in order: the best bid and ask are at the ends of the map, and matching walks
levels in price order. A hash map cannot do either cheaply.

**Order-id table: `unordered_map`, reserved up front.** Cancel and match only need to find an
exact id, with no ordering, and this table can hold 100,000+ entries, where `std::map` costs
hundreds of ns. Reserving avoids rehashing: inserting 1M entries cost 192 ns reserved versus
322 ns without, and a single rehash of a large table is a latency spike that lands in p99.9.

**Likely later optimisation:** because prices sit in a narrow band of ticks, an array indexed
by (price - lowest price) would replace the map lookup with one indexed load.

## Effect on the order book latency estimates
These are estimates built from the measured costs above, not measurements of the book.

| Operation | First estimate (p50) | Revised estimate (p50) | What changed |
|---|---|---|---|
| add, rests | 100-200 ns | 150-350 ns | Id-table insert costs 190-320 ns per insert at 1M entries, not 30-60 ns. Less if the table is smaller or reserved. |
| cancel | 106-223 ns | 110-230 ns | Id lookup measured 41 ns at 1M entries (lower than 50-100). Level lookup 26 ns. Little net change. |
| match (one full fill) | 124-355 ns | 130-400 ns | A cold node costs a RAM access, measured 110-195 ns. |

The tail (p99 and above) is not estimated from these tables. Rehashing and cache misses on a
large book are the likely causes, to be confirmed by the benchmark.
