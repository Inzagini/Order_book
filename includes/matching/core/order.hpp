#pragma once
#include "types.hpp"
namespace matching {

enum Side { BUY, SELL };
enum OrderType { BID, ASK };
enum OrderStatus { NEW, PARTIALY_FILLED, FILLED, CANCELLED, REJECTED };
enum RejectReason { NONE, POOL_EXHAUSTED, DUPLICATED_ID, UNKNOWN_ID };

struct Order {
    Id id{};
    Quantity quantity{};
    Quantity filled{};
    Price price{};
    Side side{Side::BUY};
    OrderType order_ype{OrderType::BID};
    TimeStamp time_tamp{};
    Order* prev = nullptr;
    Order* next = nullptr;
};

} // namespace matching
