#include "matching/book/order_book.hpp"
#include "matching/core/order.hpp"
#include <gtest/gtest.h>
#include <optional>

namespace {

static void check_invariants(const matching::OrderBook& book) {
    ASSERT_FALSE(book.is_crossed());
    ASSERT_EQ(book.id_index_size(), book.resting_count());
}

TEST(OrderBookTest, BuyAgainstRestingAsk) {
    matching::OrderBook book(64);
    book.add_limit(1, 100, 5, matching::Side::SELL);
    auto r = book.add_limit(2, 100, 5, matching::Side::BUY);
    ASSERT_EQ(r.trade.size(), 1);
    ASSERT_EQ(r.trade[0].price, 100);
    ASSERT_EQ(r.trade[0].quantity, 5);
    ASSERT_EQ(r.trade[0].buyer_id, 2);
    ASSERT_EQ(r.trade[0].seller_id, 1);
    ASSERT_EQ(book.resting_count(), 0);
}

TEST(OrderBookTest, PriceCross) {
    matching::OrderBook book(64);
    book.add_limit(1, 100, 5, matching::Side::SELL);
    auto r = book.add_limit(2, 102, 5, matching::Side::BUY);
    ASSERT_EQ(r.trade.size(), 1);
    ASSERT_EQ(r.trade[0].price, 100);
}

TEST(OrderBookTest, PartialFillRestAgressor) {
    matching::OrderBook book(64);
    book.add_limit(1, 100, 5, matching::Side::SELL);
    auto r = book.add_limit(2, 100, 12, matching::Side::BUY);
    ASSERT_EQ(r.trade.size(), 1);
    ASSERT_EQ(r.trade[0].quantity, 5);
    ASSERT_EQ(book.best_bid(), 100);
    ASSERT_EQ(book.best_ask(), std::nullopt);
    ASSERT_EQ(book.resting_count(), 1); // the 7-share buy remainder
    check_invariants(book);
}

TEST(OrderBookTest, PartialFillFullyConsumedAgressor) {
    matching::OrderBook book(64);
    book.add_limit(1, 100, 10, matching::Side::SELL); // resting
    book.add_limit(2, 100, 10, matching::Side::SELL); // resting, later
    auto r = book.add_limit(3, 100, 4, matching::Side::BUY);
    ASSERT_EQ(r.trade.size(), 1);
    ASSERT_EQ(r.trade[0].seller_id, 1); // earlier ask matched first
    ASSERT_EQ(r.trade[0].quantity, 4);
    // Now a second buy should hit id=1 for 6, then id=2 for 4.
    auto r2 = book.add_limit(4, 100, 10, matching::Side::BUY);
    ASSERT_EQ(r2.trade.size(), 2);
    ASSERT_EQ(r2.trade[0].seller_id, 1);
    ASSERT_EQ(r2.trade[0].quantity, 6);
    ASSERT_EQ(r2.trade[1].seller_id, 2);
    ASSERT_EQ(r2.trade[1].quantity, 4);
}

TEST(OrderBookTest, MultiLevelSweep) {
    matching::OrderBook book(64);
    book.add_limit(1, 100, 5, matching::Side::SELL);
    book.add_limit(2, 101, 5, matching::Side::SELL);
    book.add_limit(3, 102, 5, matching::Side::SELL);
    auto r = book.add_limit(4, 102, 12, matching::Side::BUY);
    ASSERT_EQ(r.trade.size(), 3);
    ASSERT_EQ(r.trade[0].price, 100);
    ASSERT_EQ(r.trade[0].quantity, 5);
    ASSERT_EQ(r.trade[1].price, 101);
    ASSERT_EQ(r.trade[1].quantity, 5);
    ASSERT_EQ(r.trade[2].price, 102);
    ASSERT_EQ(r.trade[2].quantity, 2);
    ASSERT_EQ(book.best_ask(), 102);
}

TEST(OrderBookTest, PricePriority) {
    matching::OrderBook book(64);
    book.add_limit(1, 101, 5, matching::Side::SELL); // arrived first, worse price
    book.add_limit(2, 100, 5, matching::Side::SELL); // arrived second, better price
    auto r = book.add_limit(3, 101, 5, matching::Side::BUY);
    ASSERT_EQ(r.trade.size(), 1);
    ASSERT_EQ(r.trade[0].seller_id, 2); // the 100 ask, not the 101
}

TEST(OrderBookTest, TimePriority) {
    matching::OrderBook book(64);
    book.add_limit(1, 100, 5, matching::Side::SELL);
    book.add_limit(2, 100, 5, matching::Side::SELL);
    auto r = book.add_limit(3, 100, 5, matching::Side::BUY);
    ASSERT_EQ(r.trade.size(), 1);
    ASSERT_EQ(r.trade[0].seller_id, 1); // earlier order
    // id=2 is untouched:
    ASSERT_EQ(book.resting_count(), 1);
}

TEST(OrderBookTest, NoCrossing) {
    matching::OrderBook book(64);
    book.add_limit(1, 100, 5, matching::Side::SELL);
    auto r = book.add_limit(2, 99, 5, matching::Side::BUY);
    ASSERT_TRUE(r.trade.empty());
    ASSERT_EQ(book.best_bid(), 99);
    ASSERT_EQ(book.best_ask(), 100);
    check_invariants(book);
}

TEST(OrderBookTest, EmptyBook) {
    matching::OrderBook book(64);
    auto r = book.add_limit(1, 100, 5, matching::Side::BUY);
    ASSERT_TRUE(r.trade.empty());
    ASSERT_EQ(book.best_bid(), 100);
    ASSERT_EQ(book.best_ask(), std::nullopt);
    ASSERT_EQ(book.resting_count(), 1);
}

TEST(OrderBookCancleTest, CancleHeadOfLevel) {
    matching::OrderBook book(64);
    book.add_limit(1, 100, 5, matching::Side::SELL);
    book.add_limit(2, 100, 5, matching::Side::SELL);
    auto cancelled = book.cancel(1);
    ASSERT_EQ(cancelled.updates[0].order_status, matching::OrderStatus::CANCELLED);
    ASSERT_EQ(book.resting_count(), 1);

    // id=2 should now be the sole order; a buy must match id=2.
    auto r = book.add_limit(3, 100, 5, matching::Side::BUY);
    ASSERT_EQ(r.trade.size(), 1);
    ASSERT_EQ(r.trade[0].seller_id, 2);
}

TEST(OrderBookCancleTest, CancleMidOfLevel) {
    matching::OrderBook book(64);
    book.add_limit(1, 100, 5, matching::Side::SELL);
    book.add_limit(2, 100, 5, matching::Side::SELL);
    book.add_limit(3, 100, 5, matching::Side::SELL);
    auto cancelled = book.cancel(2);
    ASSERT_EQ(cancelled.updates[0].order_status, matching::OrderStatus::CANCELLED);

    auto r = book.add_limit(9, 100, 10, matching::Side::BUY);
    // id=2 should now be the sole order; a buy must match id=2.
    ASSERT_EQ(r.trade.size(), 2);
    ASSERT_EQ(r.trade[0].seller_id, 1);
    ASSERT_EQ(r.trade[1].seller_id, 3);
}

TEST(OrderBookCancleTest, CancleSoleSellOrder) {
    matching::OrderBook book(64);
    book.add_limit(1, 100, 5, matching::Side::SELL);
    auto cancelled = book.cancel(1);
    ASSERT_EQ(cancelled.updates[0].order_status, matching::OrderStatus::CANCELLED);
    ASSERT_EQ(book.best_bid(), std::nullopt);
    ASSERT_EQ(book.resting_count(), 0);
}

TEST(OrderBookCancleTest, CancleSoleBUYOrder) {
    matching::OrderBook book(64);
    book.add_limit(1, 100, 5, matching::Side::BUY);
    auto cancelled = book.cancel(1);
    ASSERT_EQ(cancelled.updates[0].order_status, matching::OrderStatus::CANCELLED);
    ASSERT_EQ(book.best_ask(), std::nullopt);
    ASSERT_EQ(book.resting_count(), 0);
}

TEST(OrderBookCancleTest, CancleNonexistOrder) {
    matching::OrderBook book(64);
    auto r = book.cancel(999);
    ASSERT_EQ(r.updates[0].order_status, matching::OrderStatus::REJECTED);
    ASSERT_EQ(r.updates[0].reject_reason, matching::RejectReason::UNKNOWN_ID);
}

TEST(OrderBookCancleTest, CancleAlreadyFilledOrder) {
    matching::OrderBook book(64);
    book.add_limit(1, 100, 5, matching::Side::SELL);
    book.add_limit(2, 100, 5, matching::Side::BUY);
    auto r = book.cancel(1);
    ASSERT_EQ(r.updates[0].order_status, matching::OrderStatus::REJECTED);
}

TEST(OrderBookModifyTest, PriceChangeMovesOrderToNewLevelAtBack) {
    matching::OrderBook book(64);
    book.add_limit(1, 100, 5, matching::Side::SELL);
    book.add_limit(2, 100, 5, matching::Side::SELL);

    auto r = book.modify(1, 99, 5);
    ASSERT_EQ(r.updates[0].order_status, matching::OrderStatus::CANCELLED);
    ASSERT_EQ(book.best_ask(), 99);
}

TEST(OrderBookModifyTest, QuantityChangeLosesTimePriority) {
    matching::OrderBook book(64);
    book.add_limit(1, 100, 5, matching::Side::SELL);
    book.add_limit(2, 100, 5, matching::Side::SELL);

    auto modified = book.modify(1, 100, 3);
    ASSERT_EQ(modified.updates[0].order_status, matching::OrderStatus::CANCELLED);

    auto r = book.add_limit(9, 100, 5, matching::Side::BUY);

    ASSERT_EQ(r.trade.size(), 1);
    ASSERT_EQ(r.trade[0].seller_id, 2);
}

TEST(OrderBookModifyTest, AggressivePriceCanTradeImmediately) {
    matching::OrderBook book(64);
    book.add_limit(1, 99, 5, matching::Side::BUY);
    book.add_limit(2, 101, 5, matching::Side::SELL);

    // Modify bid to 101, crossing the ask.
    auto r = book.modify(1, 101, 5);
    ASSERT_EQ(r.updates[0].order_status, matching::OrderStatus::CANCELLED);

    ASSERT_EQ(book.resting_count(), 0);
}

TEST(OrderBookModifyTest, UnknownIdReturnsFalse) {
    matching::OrderBook book(64);

    auto r = book.modify(999, 100, 5);
    ASSERT_EQ(r.updates[0].order_status, matching::OrderStatus::REJECTED);
    ASSERT_EQ(r.updates[0].reject_reason, matching::RejectReason::UNKNOWN_ID);
}
} // namespace
