#include "matching/book/order_book.hpp"
#include "matching/core/order.hpp"
#include "matching/event/event.hpp"

namespace matching {

OrderBook::OrderBook(std::size_t capacity) : pool_(capacity) {}

MatchingResult OrderBook::add_limit(Id id, Price price, Quantity qty, Side side) {
    MatchingResult result;
    Order agressor{id, qty, 0, price, side};

    if (side == Side::BUY) match_ask(agressor, result);
    else match_bid(agressor, result);

    if (agressor.filled < agressor.quantity) {
        Order* slot = pool_.allocate();
        if (!slot) {
            result.updates.push_back(OrderUpdate{.order_id = agressor.id,
                                                 .order_status = OrderStatus::REJECTED,
                                                 .reject_reason = RejectReason::POOL_EXHAUSTED,
                                                 .price = agressor.price,
                                                 .filled = agressor.filled,
                                                 .remaining = agressor.quantity});
            return result;
        }
        rest_order(agressor, slot);
    }

    result.updates.push_back(OrderUpdate{
        .order_id = agressor.id,
        .order_status = (agressor.filled == 0)                   ? OrderStatus::NEW
                        : (agressor.quantity == agressor.filled) ? OrderStatus::FILLED
                                                                 : OrderStatus::PARTIALY_FILLED,
        .price = agressor.price,
        .filled = agressor.filled,
        .remaining = agressor.quantity - agressor.filled,
    });

    return result;
}

void OrderBook::match_ask(Order& agressor, MatchingResult& result) {
    while (agressor.filled < agressor.quantity && !asks_.empty()) {
        auto level_it = asks_.begin();
        const Price best_ask = level_it->first;

        if (agressor.price < best_ask) break;

        PriceLevel& level = level_it->second;
        Order* rest_order = level.head();

        const Quantity agressor_remain = agressor.quantity - agressor.filled;
        const Quantity rest_remain = rest_order->quantity - rest_order->filled;
        const Quantity trade_qty = std::min(rest_remain, agressor_remain);

        result.trade.push_back({Trade{.price = best_ask,
                                      .quantity = trade_qty,
                                      .buyer_id = agressor.id,
                                      .seller_id = rest_order->id}});

        agressor.filled += trade_qty;

        const bool rest_fully_filled = level.record_fill(rest_order, trade_qty);

        result.updates.push_back(OrderUpdate{
            .order_id = rest_order->id,
            .order_status = rest_fully_filled ? OrderStatus::FILLED : OrderStatus::PARTIALY_FILLED,
            .price = rest_order->price,
            .filled = rest_order->filled,
            .remaining = rest_order->quantity - rest_order->filled,
        });

        if (rest_fully_filled) {
            id_index_.erase(rest_order->id);
            pool_.dealocate(rest_order);
        }

        if (level.empty()) asks_.erase(level_it);
    }
}

void OrderBook::match_bid(Order& agressor, MatchingResult& result) {
    while (agressor.filled < agressor.quantity && !bids_.empty()) {
        auto level_it = bids_.begin();
        Price best_bid = level_it->first;

        if (agressor.price > best_bid) break;

        PriceLevel& level = level_it->second;
        Order* rest_order = level.head();

        const std::size_t agressor_remain = agressor.quantity - agressor.filled;
        const std::size_t rest_remain = rest_order->quantity - rest_order->filled;
        const Quantity trade_qty = std::min(agressor_remain, rest_remain);

        result.trade.push_back(Trade{.price = best_bid,
                                     .quantity = trade_qty,
                                     .buyer_id = rest_order->id,
                                     .seller_id = agressor.id});

        agressor.filled += trade_qty;

        const bool rest_fully_filled = level.record_fill(rest_order, trade_qty);

        result.updates.push_back(OrderUpdate{
            .order_id = rest_order->id,
            .order_status = rest_fully_filled ? OrderStatus::FILLED : OrderStatus::PARTIALY_FILLED,
            .price = rest_order->price,
            .filled = rest_order->filled,
            .remaining = rest_order->quantity - rest_order->filled,
        });

        if (rest_fully_filled) {
            id_index_.erase(rest_order->id);
            pool_.dealocate(rest_order);
        }

        if (level.empty()) bids_.erase(level_it);
    }
}

void OrderBook::rest_order(const Order& agressor, Order* slot) {
    *slot = agressor;
    slot->next = nullptr;
    slot->prev = nullptr;

    if (agressor.side == Side::BUY)
        bids_.try_emplace(agressor.price, agressor.price).first->second.push_back(slot);
    else asks_.try_emplace(agressor.price, agressor.price).first->second.push_back(slot);

    id_index_.emplace(agressor.id, slot);
}

std::optional<Price> OrderBook::best_ask() const noexcept {
    if (asks_.empty()) return std::nullopt;
    return asks_.begin()->first;
}

std::optional<Price> OrderBook::best_bid() const noexcept {
    if (bids_.empty()) return std::nullopt;
    return bids_.begin()->first;
}

bool OrderBook::is_crossed() const noexcept {
    const auto ask = best_ask();
    const auto bid = best_bid();
    return ask && bid && *bid >= *ask;
}

std::size_t OrderBook::resting_count() const noexcept {
    std::size_t total{};
    for (const auto& [_, level] : asks_) total += level.size();
    for (const auto& [_, level] : bids_) total += level.size();
    return total;
}

MatchingResult OrderBook::cancel(Id order_id) {
    MatchingResult result;

    auto id_it = id_index_.find(order_id);
    if (id_it == id_index_.end()) {
        result.updates.push_back(OrderUpdate{
            .order_id = order_id,
            .order_status = OrderStatus::REJECTED,
            .reject_reason = RejectReason::UNKNOWN_ID,
        });

        return result;
    }

    Order* order = id_it->second;
    id_index_.erase(order->id);

    result.updates.push_back(OrderUpdate{.order_id = order_id,
                                         .order_status = OrderStatus::CANCELLED,
                                         .price = order->price,
                                         .filled = order->filled,
                                         .remaining = order->quantity - order->filled});

    if (order->side == Side::BUY) {
        auto level_it = bids_.find(order->price);
        level_it->second.remove(order);
        if (level_it->second.empty())
            bids_.erase(level_it->first); // remove the price level when empty
    } else {
        auto level_it = asks_.find(order->price);
        level_it->second.remove(order);
        if (level_it->second.empty()) asks_.erase(level_it->first);
    }

    pool_.dealocate(order);

    return result;
}

// total lost priority when there is modification, maybe change when qty
// increase preseve origininal and add more to back of the queue
MatchingResult OrderBook::modify(Id order_id, Price new_price, Quantity new_qty) {
    MatchingResult result;

    auto id_it = id_index_.find(order_id);
    if (id_it == id_index_.end()) {
        result.updates.push_back(OrderUpdate{.order_id = order_id,
                                             .order_status = OrderStatus::REJECTED,
                                             .reject_reason = RejectReason::UNKNOWN_ID});
        return result;
    }

    Order* order = id_it->second;
    Side side = order->side;

    auto cancelled = cancel(order->id);
    result.updates.insert(result.updates.end(), cancelled.updates.begin(), cancelled.updates.end());

    auto added = add_limit(order->id, new_price, new_qty, side);
    result.trade.insert(result.trade.end(), added.trade.begin(), added.trade.end());
    result.updates.insert(result.updates.end(), added.updates.begin(), added.updates.end());

    return result;
}

std::size_t OrderBook::id_index_size() const noexcept { return id_index_.size(); }
} // namespace matching
