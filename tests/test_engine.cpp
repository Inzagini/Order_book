#include <gtest/gtest.h>

#include "matching/diagnostics/invariants.hpp"
#include <matching/engine/matching_engine.hpp>

using namespace matching;

// Small helper to capture events for assertions.
struct RecordingSink {
    std::vector<Event> events;
    void operator()(const Event& e) { events.push_back(e); }
};

TEST(Engine, NewOrderEmitsSingleNewUpdate) {
    RecordingSink sink;
    MatchingEngine engine(64, [&](const Event& e) { sink(e); });

    engine.process(NewOrder{1, 100, 5, Side::SELL, 10});

    ASSERT_EQ(sink.events.size(), 1);
    auto& u = std::get<OrderUpdate>(sink.events[0]);
    ASSERT_EQ(u.order_id, 1);
    ASSERT_EQ(u.order_status, OrderStatus::NEW);
    ASSERT_EQ(u.price, 100);
    ASSERT_EQ(u.remaining, 5);
    ASSERT_EQ(u.timestamp, 10);
    check_invariants(engine.book());
}

TEST(Engine, CrossingOrderEmitsTradeThenRestingThenAggressorUpdate) {
    RecordingSink sink;
    MatchingEngine engine(64, [&](const Event& e) { sink(e); });

    engine.process(NewOrder{1, 100, 5, Side::SELL, 10});
    engine.process(NewOrder{2, 100, 5, Side::BUY, 20});

    // 1 (NEW sell) + 1 Trade + 1 resting FILLED + 1 aggressor FILLED
    ASSERT_EQ(sink.events.size(), 4u);

    // Order 1 produced just the NEW update.
    {
        auto& u = std::get<OrderUpdate>(sink.events[0]);
        EXPECT_EQ(u.order_id, 1u);
        EXPECT_EQ(u.order_status, OrderStatus::NEW);
    }
    // Event 1: Trade.
    {
        auto& t = std::get<Trade>(sink.events[1]);
        EXPECT_EQ(t.trader_id, 1u);
        EXPECT_EQ(t.price, 100);
        EXPECT_EQ(t.quantity, 5u);
        EXPECT_EQ(t.buyer_id, 2u);
        EXPECT_EQ(t.seller_id, 1u);
        EXPECT_EQ(t.trader_side, Side::BUY);
        EXPECT_EQ(t.timestamp, 20u);
    }
    // Event 2: resting sell FILLED.
    {
        auto& u = std::get<OrderUpdate>(sink.events[2]);
        EXPECT_EQ(u.order_id, 1u);
        EXPECT_EQ(u.order_status, OrderStatus::FILLED);
        EXPECT_EQ(u.remaining, 0u);
    }
    // Event 3: aggressor buy FILLED.
    {
        auto& u = std::get<OrderUpdate>(sink.events[3]);
        EXPECT_EQ(u.order_id, 2u);
        EXPECT_EQ(u.order_status, OrderStatus::FILLED);
        EXPECT_EQ(u.remaining, 0u);
    }
    check_invariants(engine.book());
}

TEST(Engine, CancelEmitsCancelledUpdate) {
    RecordingSink sink;
    MatchingEngine engine(64, [&](const Event& e) { sink(e); });

    engine.process(NewOrder{1, 100, 5, Side::SELL, 10});
    sink.events.clear(); // discard the NEW event

    engine.process(CancelOrder{1, 20});

    ASSERT_EQ(sink.events.size(), 1u);
    auto& u = std::get<OrderUpdate>(sink.events[0]);
    EXPECT_EQ(u.order_id, 1u);
    EXPECT_EQ(u.order_status, OrderStatus::CANCELLED);
    EXPECT_EQ(u.timestamp, 20u);
    check_invariants(engine.book());
}

TEST(Engine, ModifyEmitsCancelledThenNewForSameId) {
    RecordingSink sink;
    MatchingEngine engine(64, [&](const Event& e) { sink(e); });

    engine.process(NewOrder{1, 100, 5, Side::SELL, 10});
    sink.events.clear();

    engine.process(ModifyOrder{1, 99, 5, 20});

    // Expect: CANCELLED (old) then NEW (at price 99). Both for id=1.
    ASSERT_EQ(sink.events.size(), 2u);

    auto& u0 = std::get<OrderUpdate>(sink.events[0]);
    EXPECT_EQ(u0.order_id, 1u);
    EXPECT_EQ(u0.order_status, OrderStatus::CANCELLED);

    auto& u1 = std::get<OrderUpdate>(sink.events[1]);
    EXPECT_EQ(u1.order_id, 1u);
    EXPECT_EQ(u1.order_status, OrderStatus::NEW);
    EXPECT_EQ(u1.price, 99);
    EXPECT_EQ(u1.timestamp, 20u);
}

TEST(Engine, CancelUnknownIdEmitsRejectedUpdate) {
    RecordingSink sink;
    MatchingEngine engine(64, [&](const Event& e) { sink(e); });

    engine.process(CancelOrder{999, 10});

    ASSERT_EQ(sink.events.size(), 1u);
    auto& u = std::get<OrderUpdate>(sink.events[0]);
    EXPECT_EQ(u.order_id, 999u);
    EXPECT_EQ(u.order_status, OrderStatus::REJECTED);
    EXPECT_EQ(u.reject_reason, RejectReason::UNKNOWN_ID);
}

TEST(Engine, PoolExhaustionProducesRejectedUpdate) {
    RecordingSink sink;
    MatchingEngine engine(2, [&](const Event& e) { sink(e); });

    engine.process(NewOrder{1, 100, 5, Side::SELL, 1}); // rests
    engine.process(NewOrder{2, 101, 5, Side::SELL, 2}); // rests
    engine.process(NewOrder{3, 102, 5, Side::SELL, 3}); // pool exhausted → reject

    ASSERT_FALSE(sink.events.empty());
    auto& last = std::get<OrderUpdate>(sink.events.back());
    EXPECT_EQ(last.order_id, 3u);
    EXPECT_EQ(last.order_status, OrderStatus::REJECTED);
    EXPECT_EQ(last.reject_reason, RejectReason::POOL_EXHAUSTED);
}
