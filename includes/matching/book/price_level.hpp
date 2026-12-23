#pragma once

#include "matching/core/order.hpp"
#include "matching/core/types.hpp"
#include <cassert>
#include <cstddef>
namespace matching {

class PriceLevel {
public:
    PriceLevel() = default;
    ~PriceLevel() = default;
    explicit PriceLevel(Price price) : price_(price) {}

    PriceLevel(const PriceLevel&) = delete;
    PriceLevel operator=(const PriceLevel&) = delete;
    PriceLevel(PriceLevel&&) = delete;
    PriceLevel operator=(PriceLevel&&) = delete;

    void push_back(Order* order) noexcept;
    Order* pop_front();
    void remove(Order* order) noexcept;
    bool record_fill(Order* order, Quantity quantity) noexcept;

    bool empty() const noexcept { return head_ == nullptr; }
    Price price() const noexcept { return price_; }
    Quantity quantity() const noexcept { return total_quantity_; }
    std::size_t size() const noexcept { return size_; }
    Order* head() const noexcept { return head_; }
    Order* tail() const noexcept { return tail_; }

private:
    Price price_ = 0;
    Quantity total_quantity_ = 0;
    std::size_t size_ = 0;
    Order* head_ = nullptr;
    Order* tail_ = nullptr;
};

inline void PriceLevel::push_back(Order* order) noexcept {
    if (!order) return;
    order->prev = tail_;
    order->next = nullptr;

    if (tail_) tail_->next = order;
    else head_ = order;
    tail_ = order;

    total_quantity_ += order->quantity - order->filled;
    size_++;
}

inline void PriceLevel::remove(Order* order) noexcept {
    if (!order) return;
    if (order->prev) order->prev->next = order->next;
    else head_ = order->next;

    if (order->next) order->next->prev = order->prev;
    else tail_ = order->prev;

    order->prev = nullptr;
    order->next = nullptr;

    total_quantity_ -= order->quantity - order->filled;
    size_--;
}

inline Order* PriceLevel::pop_front() {
    Order* front = head_;

    if (front) remove(front);
    return front;
}

inline bool PriceLevel::record_fill(Order* order, Quantity quantity) noexcept {
    assert(quantity <= order->quantity - order->filled);
    order->filled += quantity;
    total_quantity_ -= quantity;

    if (order->quantity == order->filled) {
        remove(order);
        return true;
    }
    return false;
}
} // namespace matching
