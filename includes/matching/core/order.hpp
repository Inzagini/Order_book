#pragma once
#include "types.hpp"
namespace matching {

enum Side { BUY, SELL };
enum OrderType { BID, ASK };

struct Order {

  Id        id{};
  Quantity  quantity{};
  Quantity  filled{};
  Price     price{};
  Side      side{Side::BUY};
  OrderType order_ype{OrderType::BID};
  TimeStamp time_tamp{};
  Order*    prev = nullptr;
  Order*    next = nullptr;
};

} // namespace matching
