#pragma once

#include "matching/core/order.hpp"
#include <cstddef>
#include <memory>
#include <vector>

namespace matching {

class OrderPool {

public:
  explicit OrderPool(std::size_t capacity)
      : storage_(std::make_unique<Order[]>(capacity)), capacity_(capacity) {
    free_list_.reserve(capacity);

    for (std::size_t i{capacity}; i > 0; i--) {
      free_list_.push_back(&storage_[i - 1]);
    }
  }

  OrderPool(const OrderPool &) = delete;
  OrderPool &operator=(const OrderPool &) = delete;
  OrderPool(OrderPool &&) = delete;
  OrderPool &operator=(OrderPool &&) = delete;

  Order *allocate() noexcept {
    if (free_list_.empty()) return nullptr;

    Order *slot = free_list_.back();
    free_list_.pop_back();
    return ::new (static_cast<void *>(slot)) Order{};
  }

  void dealocate(Order *order) noexcept {
    if (!order) return;

    order->~Order();
    free_list_.push_back(order);
  }

  std::size_t capacity() { return capacity_; };
  std::size_t avaiable() { return free_list_.size(); };
  std::size_t inUse() {return capacity_ - free_list_.size();};

private:
  std::unique_ptr<Order[]> storage_;
  std::size_t capacity_;
  std::vector<Order *> free_list_;
};

} // namespace matching
