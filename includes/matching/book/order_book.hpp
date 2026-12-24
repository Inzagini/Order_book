#pragma once

#include "matching/book/price_level.hpp"
#include "matching/core/types.hpp"
#include "matching/event/event.hpp"
#include "matching/memory/order_pool.hpp"
#include <algorithm>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

namespace matching {

struct MatchingResult {
    std::vector<Trade> trade;
    std::vector<OrderUpdate> updates;
};

class OrderBook {
public:
    explicit OrderBook(std::size_t capacity);

    // match again opposite side, then create an limit order
    MatchingResult add_limit(Id id, Price price, Quantity qty, Side side);
    MatchingResult cancel(Id order_id);
    MatchingResult modify(Id order_id, Price new_price, Quantity new_qty);

    // helper function for testing
    std::optional<Price> best_bid() const noexcept;
    std::optional<Price> best_ask() const noexcept;
    bool is_crossed() const noexcept;
    std::size_t resting_count() const noexcept;
    std::size_t id_index_size() const noexcept;

private:
    std::map<Price, PriceLevel, std::greater<Price>> bids_;
    std::map<Price, PriceLevel> asks_;
    std::unordered_map<Id, Order*> id_index_;
    OrderPool pool_;

    void match_ask(Order& agressor, MatchingResult& result);
    void match_bid(Order& agressor, MatchingResult& result);

    // unfilled agressor go to rest
    void rest_order(const Order& agressor, Order* slot);
};
} // namespace matching
