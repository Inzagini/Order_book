#pragma once

#include "matching/book/order_book.hpp"
#include "matching/event/event.hpp"
#include <cstddef>
#include <functional>
namespace matching {

class MatchingEngine {
    using EventSink = std::function<void(const Event&)>;

public:
    MatchingEngine(std::size_t capacity, EventSink sink);

    void process(const Command& command);

    void on_new_order(const NewOrder& newOrder);
    void on_cancel(const CancelOrder& cancelOrder);
    void on_modify(const ModifyOrder& modifyOrder);

    const OrderBook& book() const noexcept { return book_; }

private:
    OrderBook book_;
    EventSink sink_;
    std::uint64_t next_trade_id_{1};
};
} // namespace matching
