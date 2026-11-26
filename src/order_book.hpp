#pragma once
#include <cstddef>
#include <optional>
#include <vector>

#include "types.hpp"

namespace ob {

// A limit order book with price-time priority.
//
// Rules the tests enforce (read them before designing):
//  - A buy matches against the lowest asks at or below its price; a sell matches
//    against the highest bids at or above its price.
//  - Better price first. At the same price, earlier arrival first.
//  - Trades execute at the RESTING (maker) order's price.
//  - Whatever quantity is left after matching rests in the book.
//  - Order ids are unique. Adding a duplicate id is a precondition violation.
class OrderBook {
public:
    // Matches `o` against the opposite side, then rests any remainder.
    // Returns the trades produced, in execution order.
    std::vector<Trade> add(const Order& o);

    // Removes a resting order. Returns false if the id is not resting
    // (never existed, already filled, or already cancelled).
    bool cancel(OrderId id);

    // Changes a resting order's quantity. Returns false if the id is not resting
    // or new_qty == 0 (use cancel for that).
    //  - Reducing quantity KEEPS the order's place in the queue.
    //  - Increasing quantity LOSES it: the order goes to the back of its level.
    // Price changes are done as cancel + add.
    bool modify(OrderId id, Qty new_qty);

    std::optional<Price> best_bid() const;
    std::optional<Price> best_ask() const;

    // Total resting quantity at exactly this price on this side (0 if none).
    Qty depth_at(Side side, Price price) const;

    // Number of resting orders on both sides.
    std::size_t order_count() const;

private:
    // YOUR DESIGN GOES HERE.
    // Questions to answer in docs/BRIEF.md before you write code:
    //  1. What container holds price levels, per side, and why?
    //  2. What holds the orders within one level, so time priority is cheap?
    //  3. How does cancel(id) find an order without scanning every level?
};

}  // namespace ob
