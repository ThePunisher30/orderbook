# Design brief (fill this in BEFORE writing the matching code)

Write short answers. Wrong-but-reasoned is fine; we revise after profiling.

## Questions (Week 7)
1. Price levels, per side: which container, and what does each operation cost?
   Candidates: `std::map`, sorted `std::vector`, array indexed by price tick.
   Which one do bids need differently from asks (best = highest vs lowest)?
2. Orders within one level: what structure makes "first in, first out" and
   "remove from the middle" both cheap?
3. `cancel(id)`: how do you find the order and its level in O(1) or O(log n)?
   What must stay valid when other orders are inserted or erased?
4. What happens to a level when its last order leaves? Who cleans it up?
5. Where could `add` allocate memory? Which of those allocations could you remove later?

## Build order (follow the tests top to bottom)
| Week | Goal | Tests that should go green |
|------|------|----------------------------|
| 7  | Resting orders, depth, best bid/ask | Phase A |
| 8  | Price-time matching | Phase B |
| 9  | Cancel and modify | Phases C and D |
| 9  | Randomized test against a naive O(n) reference book you write | new `tests/test_random.cpp` |
| 10 | Benchmarks, README numbers | `bench_book` |

Run the tests after every small change. Make one test pass at a time.

## Rules for yourself
- No floating point for prices.
- No `new`/`delete` in the matching loop once you reach optimization (Phase 2 of the planner).
- Every optimization needs a before and after number in the README.

## Optimization ideas for later (do not start yet)
- Replace per-level `std::list` with an intrusive list or index-linked slab.
- Replace `std::map` with a flat or array-indexed structure; measure.
- Pool-allocate orders. Reserve the id to order lookup table.
- Return trades through a caller-supplied buffer instead of a `std::vector`.
