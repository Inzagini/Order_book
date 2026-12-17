#pragma once

#include "matching/core/order.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace matching {

class OrderPool {

public:
  explicit OrderPool(std::size_t capacity)
      : storage_(std::make_unique<Order[]>(capacity)), capacity_(capacity), is_free_(capacity, 1){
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
    is_free_[slot - storage_.get()] = 0;
    return ::new (static_cast<void *>(slot)) Order{};
  }

  void dealocate(Order *order) noexcept {
    if (!order) return;

    Order* begin = storage_.get();
    Order* end = begin + capacity_;
    if (std::less<Order*>{}(order, begin) || !std::less<Order*>{}(order,
 end)) return;

    const std::size_t i = static_cast<std::size_t>(order - begin);
    if (is_free_[i]) return;

    order->~Order();
    is_free_[i] = 1;
    free_list_.push_back(order);
  }

  std::size_t capacity() { return capacity_; };
  std::size_t avaiable() { return free_list_.size(); };
  std::size_t inUse() {return capacity_ - free_list_.size();};

private:
  std::unique_ptr<Order[]> storage_;
  std::size_t capacity_;
  std::vector<Order *> free_list_;
  std::vector<std::uint8_t> is_free_;
};

} // namespace matching
