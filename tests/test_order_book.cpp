#include "../src/order_book.hpp"
#include "test_harness.hpp"

using namespace ob;

static Order buy(OrderId id, Price p, Qty q) { return {id, Side::Buy, p, q}; }
static Order sell(OrderId id, Price p, Qty q) { return {id, Side::Sell, p, q}; }
static Trade trade(OrderId taker, OrderId maker, Price p, Qty q) { return {taker, maker, p, q}; }

// ---- Phase A: resting orders (no matching yet) ----------------------------

TEST(empty_book_has_no_best_prices) {
    OrderBook b;
    CHECK(!b.best_bid().has_value());
    CHECK(!b.best_ask().has_value());
    CHECK_EQ(b.order_count(), 0);
}

TEST(buy_rests_and_sets_best_bid) {
    OrderBook b;
    auto trades = b.add(buy(1, 100, 10));
    CHECK(trades.empty());
    CHECK(b.best_bid() == Price{100});
    CHECK_EQ(b.depth_at(Side::Buy, 100), 10);
    CHECK_EQ(b.order_count(), 1);
}

TEST(sell_rests_and_sets_best_ask) {
    OrderBook b;
    b.add(sell(1, 105, 10));
    CHECK(b.best_ask() == Price{105});
    CHECK_EQ(b.depth_at(Side::Sell, 105), 10);
}

TEST(best_bid_is_highest_and_best_ask_is_lowest) {
    OrderBook b;
    b.add(buy(1, 99, 5));
    b.add(buy(2, 101, 5));
    b.add(buy(3, 100, 5));
    b.add(sell(4, 110, 5));
    b.add(sell(5, 108, 5));
    b.add(sell(6, 109, 5));
    CHECK(b.best_bid() == Price{101});
    CHECK(b.best_ask() == Price{108});
}

TEST(same_price_orders_aggregate_depth) {
    OrderBook b;
    b.add(buy(1, 100, 10));
    b.add(buy(2, 100, 25));
    CHECK_EQ(b.depth_at(Side::Buy, 100), 35);
    CHECK_EQ(b.order_count(), 2);
}

TEST(non_crossing_orders_do_not_trade) {
    OrderBook b;
    b.add(sell(1, 101, 10));
    auto trades = b.add(buy(2, 100, 10));
    CHECK(trades.empty());
    CHECK_EQ(b.order_count(), 2);
}

// ---- Phase B: matching ------------------------------------------------------

TEST(exact_match_trades_and_clears_both_orders) {
    OrderBook b;
    b.add(sell(1, 101, 100));
    auto t = b.add(buy(2, 101, 100));
    CHECK_EQ(t.size(), 1);
    if (t.size() == 1) CHECK(t[0] == trade(2, 1, 101, 100));
    CHECK_EQ(b.order_count(), 0);
    CHECK(!b.best_ask().has_value());
}

TEST(trade_executes_at_maker_price_not_taker_price) {
    OrderBook b;
    b.add(sell(1, 100, 10));
    auto t = b.add(buy(2, 102, 10));  // willing to pay 102, gets 100
    CHECK_EQ(t.size(), 1);
    if (t.size() == 1) CHECK_EQ(t[0].price, 100);
}

TEST(seller_crossing_a_bid_trades_at_the_bid_price) {
    OrderBook b;
    b.add(buy(1, 100, 10));
    auto t = b.add(sell(2, 98, 10));
    CHECK_EQ(t.size(), 1);
    if (t.size() == 1) CHECK(t[0] == trade(2, 1, 100, 10));
}

TEST(partial_fill_leaves_remainder_on_resting_order) {
    OrderBook b;
    b.add(sell(1, 100, 100));
    auto t = b.add(buy(2, 100, 40));
    CHECK_EQ(t.size(), 1);
    if (t.size() == 1) CHECK(t[0] == trade(2, 1, 100, 40));
    CHECK_EQ(b.depth_at(Side::Sell, 100), 60);
    CHECK_EQ(b.order_count(), 1);
}

TEST(incoming_remainder_rests_after_matching) {
    OrderBook b;
    b.add(sell(1, 100, 100));
    auto t = b.add(buy(2, 100, 150));
    CHECK_EQ(t.size(), 1);
    if (t.size() == 1) CHECK_EQ(t[0].qty, 100);
    CHECK(!b.best_ask().has_value());
    CHECK(b.best_bid() == Price{100});
    CHECK_EQ(b.depth_at(Side::Buy, 100), 50);
}

TEST(time_priority_within_a_price_level) {
    OrderBook b;
    b.add(sell(1, 100, 100));  // arrives first
    b.add(sell(2, 100, 100));
    auto t = b.add(buy(3, 100, 150));
    CHECK_EQ(t.size(), 2);
    if (t.size() == 2) {
        CHECK(t[0] == trade(3, 1, 100, 100));
        CHECK(t[1] == trade(3, 2, 100, 50));
    }
}

TEST(price_priority_beats_time_priority) {
    OrderBook b;
    b.add(sell(1, 101, 100));  // earlier but worse price
    b.add(sell(2, 100, 100));
    auto t = b.add(buy(3, 101, 100));
    CHECK_EQ(t.size(), 1);
    if (t.size() == 1) CHECK(t[0] == trade(3, 2, 100, 100));
}

TEST(buy_sweeps_multiple_levels_in_order) {
    OrderBook b;
    b.add(sell(1, 100, 10));
    b.add(sell(2, 101, 10));
    b.add(sell(3, 102, 10));
    auto t = b.add(buy(4, 102, 25));
    CHECK_EQ(t.size(), 3);
    if (t.size() == 3) {
        CHECK(t[0] == trade(4, 1, 100, 10));
        CHECK(t[1] == trade(4, 2, 101, 10));
        CHECK(t[2] == trade(4, 3, 102, 5));
    }
    CHECK_EQ(b.depth_at(Side::Sell, 102), 5);
}

TEST(sell_sweeps_bids_from_highest_down) {
    OrderBook b;
    b.add(buy(1, 98, 10));
    b.add(buy(2, 100, 10));
    b.add(buy(3, 99, 10));
    auto t = b.add(sell(4, 98, 30));
    CHECK_EQ(t.size(), 3);
    if (t.size() == 3) {
        CHECK_EQ(t[0].price, 100);
        CHECK_EQ(t[1].price, 99);
        CHECK_EQ(t[2].price, 98);
    }
    CHECK_EQ(b.order_count(), 0);
}

TEST(incoming_stops_at_its_limit_price) {
    OrderBook b;
    b.add(sell(1, 100, 10));
    b.add(sell(2, 105, 10));
    auto t = b.add(buy(3, 101, 50));  // must not touch the 105 ask
    CHECK_EQ(t.size(), 1);
    CHECK(b.best_ask() == Price{105});
    CHECK(b.best_bid() == Price{101});
    CHECK_EQ(b.depth_at(Side::Buy, 101), 40);
}

// ---- Phase C: cancel --------------------------------------------------------

TEST(cancel_removes_a_resting_order) {
    OrderBook b;
    b.add(buy(1, 100, 10));
    CHECK(b.cancel(1));
    CHECK_EQ(b.order_count(), 0);
    CHECK(!b.best_bid().has_value());
}

TEST(cancel_unknown_id_returns_false) {
    OrderBook b;
    CHECK(!b.cancel(42));
}

TEST(cancel_twice_returns_false_the_second_time) {
    OrderBook b;
    b.add(buy(1, 100, 10));
    CHECK(b.cancel(1));
    CHECK(!b.cancel(1));
}

TEST(cancel_after_full_fill_returns_false) {
    OrderBook b;
    b.add(sell(1, 100, 10));
    b.add(buy(2, 100, 10));
    CHECK(!b.cancel(1));
}

TEST(cancel_middle_of_queue_keeps_the_others_in_order) {
    OrderBook b;
    b.add(sell(1, 100, 10));
    b.add(sell(2, 100, 10));
    b.add(sell(3, 100, 10));
    CHECK(b.cancel(2));
    auto t = b.add(buy(4, 100, 20));
    CHECK_EQ(t.size(), 2);
    if (t.size() == 2) {
        CHECK_EQ(t[0].maker_id, 1);
        CHECK_EQ(t[1].maker_id, 3);
    }
}

TEST(cancelling_last_order_at_a_level_removes_the_level) {
    OrderBook b;
    b.add(sell(1, 100, 10));
    b.add(sell(2, 101, 10));
    CHECK(b.cancel(1));
    CHECK(b.best_ask() == Price{101});
    CHECK_EQ(b.depth_at(Side::Sell, 100), 0);
}

// ---- Phase D: modify --------------------------------------------------------

TEST(modify_down_keeps_queue_position) {
    OrderBook b;
    b.add(sell(1, 100, 100));
    b.add(sell(2, 100, 100));
    CHECK(b.modify(1, 50));
    auto t = b.add(buy(3, 100, 60));
    CHECK_EQ(t.size(), 2);
    if (t.size() == 2) {
        CHECK(t[0] == trade(3, 1, 100, 50));
        CHECK(t[1] == trade(3, 2, 100, 10));
    }
}

TEST(modify_up_loses_queue_position) {
    OrderBook b;
    b.add(sell(1, 100, 50));
    b.add(sell(2, 100, 50));
    CHECK(b.modify(1, 150));
    auto t = b.add(buy(3, 100, 60));
    CHECK_EQ(t.size(), 2);
    if (t.size() == 2) {
        CHECK(t[0] == trade(3, 2, 100, 50));
        CHECK(t[1] == trade(3, 1, 100, 10));
    }
}

TEST(modify_updates_depth) {
    OrderBook b;
    b.add(buy(1, 100, 100));
    CHECK(b.modify(1, 30));
    CHECK_EQ(b.depth_at(Side::Buy, 100), 30);
}

TEST(modify_unknown_id_or_zero_qty_returns_false) {
    OrderBook b;
    CHECK(!b.modify(7, 10));
    b.add(buy(1, 100, 10));
    CHECK(!b.modify(1, 0));
    CHECK_EQ(b.depth_at(Side::Buy, 100), 10);
}
