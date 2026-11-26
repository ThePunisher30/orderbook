#include "order_book.hpp"

namespace ob {

// Stubs so the project builds and every behavioural test fails (red).
// Replace these with real implementations, one test at a time.

std::vector<Trade> OrderBook::add(const Order&) { return {}; }

bool OrderBook::cancel(OrderId) { return false; }

bool OrderBook::modify(OrderId, Qty) { return false; }

std::optional<Price> OrderBook::best_bid() const { return std::nullopt; }

std::optional<Price> OrderBook::best_ask() const { return std::nullopt; }

Qty OrderBook::depth_at(Side, Price) const { return 0; }

std::size_t OrderBook::order_count() const { return 0; }

}  // namespace ob
