#pragma once
#include "types.hpp"
namespace matching {

enum Side { BUY, SELL };
enum OrderType { BID, ASK };

struct Order {

  Id id;
  Quantity quantity;
  Quantity filed;
  Price price;
  Side side;
  OrderType orderType;
  TimeStamp timeStamp;
};

} // namespace matching
