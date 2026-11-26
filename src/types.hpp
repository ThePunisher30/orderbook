#pragma once
#include <cstdint>

namespace ob {

using OrderId = std::uint64_t;
// Prices are integer ticks (e.g. 10050 = 100.50 with a 0.01 tick). Never use
// floating point for prices: 0.1 + 0.2 != 0.3 and equality checks on levels break.
using Price = std::int64_t;
using Qty = std::uint32_t;

enum class Side : std::uint8_t { Buy, Sell };

struct Order {
    OrderId id;
    Side side;
    Price price;
    Qty qty;
};

// One fill between an incoming (taker) order and a resting (maker) order.
// price is always the MAKER's resting price.
struct Trade {
    OrderId taker_id;
    OrderId maker_id;
    Price price;
    Qty qty;

    friend bool operator==(const Trade&, const Trade&) = default;
};

}  // namespace ob
