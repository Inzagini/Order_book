#pragma once

#include "matching/core/order.hpp"
#include "matching/core/types.hpp"
#include <cstdint>
#include <variant>

namespace matching {
struct Trade {
    std::uint64_t trader_id{};
    Price price{};
    Quantity quantity{};
    Id buyer_id{};
    Id seller_id{};
    Side trader_side{};
    TimeStamp timestamp{};
};

struct OrderUpdate {
    Id order_id{};
    OrderStatus order_status{OrderStatus::NEW};
    RejectReason reject_reason;
    Price price{};
    Quantity filled{};
    Quantity remaining{};
    TimeStamp timestamp{};
};

using Event = std::variant<Trade, OrderUpdate>;

struct NewOrder {
    Id id{};
    Price price{};
    Quantity quantity{};
    Side side{Side::BUY};
    TimeStamp timestamp;
};

struct CancelOrder {
    Id id{};
    TimeStamp timestamp{};
};

struct ModifyOrder {
    Id id{};
    Price new_price{};
    Quantity new_quantity{};
    TimeStamp timestamp{};
};

using Command = std::variant<NewOrder, CancelOrder, ModifyOrder>;
} // namespace matching
