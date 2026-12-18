#include "matching/book/order_book.hpp"
#include "matching/book/price_level.hpp"
#include "matching/core/types.hpp"
#include "matching/event/trade.hpp"
#include <algorithm>
#include <optional>

namespace matching {

  OrderBook::OrderBook(std::size_t capacity) : pool_(capacity){}

  MatchingResult OrderBook::add_limit(Id id, Price price, Quantity qty, Side side ){
    MatchingResult result;
    Order agressor;

    agressor.id = id;
    agressor.quantity = qty;
    agressor.price = price;
    agressor.side = side;

    side == Side::BUY ?  match_ask(agressor, result) : match_bid(agressor, result);

    if (agressor.filled < agressor.quantity) rest_order(agressor);

    return result;
  }

  void OrderBook::match_ask(Order& agressor, MatchingResult& result){
    while(agressor.filled < agressor.quantity && !asks_.empty()){
      auto level_it = asks_.begin();
      const Price best_ask = level_it->first;

      if (agressor.price < best_ask) break;

      PriceLevel& level = level_it->second;
      Order* resting_order = level.head();

      const Quantity agressor_remain = agressor.quantity - agressor.filled;
      const Quantity resting_remain = resting_order->quantity - resting_order->filled;
      const Quantity trade_qty = std::min(resting_remain, agressor_remain);

      result.trade.push_back({
        Trade{
          .price = best_ask,
          .quantity = trade_qty,
          .buyer_id = agressor.id,
          .seller_id = resting_order->id
        }
      });

      agressor.filled += trade_qty;

      const bool rest_fully_filled = level.record_fill(resting_order, trade_qty);
      if (rest_fully_filled) pool_.dealocate(resting_order);

      if (level.empty()) asks_.erase(level_it);
    }
  }

  void OrderBook::match_bid(Order& agressor, MatchingResult& result){
    while (agressor.filled < agressor.quantity && !bids_.empty()){
      auto level_it = bids_.begin();
      Price best_bid = level_it->first;

      if(agressor.price > best_bid) break;

      PriceLevel& level = level_it->second;
      Order* rest_order = level.head();

      const std::size_t agressor_remain = agressor.quantity - agressor.filled;
      const std::size_t rest_remain = rest_order->quantity - rest_order->filled;
      const Quantity trade_qty = std::min(agressor_remain, rest_remain);

      result.trade.push_back(
        Trade{
        .price = best_bid,
        .quantity = trade_qty,
        .buyer_id = rest_order->id,
        .seller_id = agressor.id
      });

      agressor.filled += trade_qty;

      const bool rest_fully_filled = level.record_fill(rest_order, trade_qty);
      if (rest_fully_filled) pool_.dealocate(rest_order);

      if (level.empty()) bids_.erase(level_it);
    }
  }

  void OrderBook::rest_order(const Order& agressor){
    Order* slot = pool_.allocate();

    //TODO this will be handled later
    if (!slot) return;

    *slot = agressor;
    slot->next = nullptr;
    slot->prev = nullptr;

    if (agressor.side == Side::BUY)
      bids_.try_emplace(agressor.price, agressor.price).first->second.push_back(slot);
    else
      asks_.try_emplace(agressor.price, agressor.price).first->second.push_back(slot);
  }

  std::optional<Price> OrderBook::best_ask() const noexcept{
    if (asks_.empty()) return std::nullopt;
    return asks_.begin()->first;
  }

  std::optional<Price> OrderBook::best_bid() const noexcept{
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
}
