#include "matching/core/order.hpp"
#include "matching/memory/order_pool.hpp"
#include <atomic>
#include <cstdlib>
#include <gtest/gtest.h>
#include <new>

namespace {
std::atomic<std::size_t> g_allocations{0};
} // namespace

void* operator new(std::size_t size) {
    g_allocations.fetch_add(1, std::memory_order_relaxed);
    if (void* p = std::malloc(size ? size : 1)) return p;
    throw std::bad_alloc();
}
void* operator new[](std::size_t size) { return ::operator new(size); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }
void operator delete[](void* p, std::size_t) noexcept { std::free(p); }

namespace {

TEST(OrderPoolTest, NoAllocationsOnHotPath) {
    matching::OrderPool pool(1024);
    const auto before = g_allocations.load(std::memory_order_relaxed);

    for (int i{}; i < 1'000'000; i++) {
        matching::Order* order = pool.allocate();
        ASSERT_NE(order, nullptr);
        pool.dealocate(order);
    }

    EXPECT_EQ(g_allocations.load(std::memory_order_relaxed), before);
}

TEST(OrderPoolTest, AllocatesUntilCapacityAndThenNullptr) {
    matching::OrderPool pool(2);

    EXPECT_EQ(pool.avaiable(), std::size_t{2});
    EXPECT_NE(pool.allocate(), nullptr);
    EXPECT_NE(pool.allocate(), nullptr);
    EXPECT_EQ(pool.allocate(), nullptr);
    EXPECT_EQ(pool.avaiable(), std::size_t{0});
}

TEST(OrderPoolTest, DealocatePutsSlotBack) {
    matching::OrderPool pool(1);
    matching::Order* order = pool.allocate();

    pool.dealocate(order);

    EXPECT_EQ(pool.avaiable(), std::size_t{1});
    EXPECT_EQ(pool.allocate(), order);
}

TEST(OrderPoolTest, DealocatingNullptrIsNoop) {
    matching::OrderPool pool(1);

    pool.dealocate(nullptr);

    EXPECT_EQ(pool.avaiable(), std::size_t{1});
}

TEST(OrderPoolTest, ChurnKeepsPoolDrained) {
    matching::OrderPool pool(100);

    for (int i{}; i < 1000000; i++) {
        matching::Order* order = pool.allocate();
        ASSERT_NE(order, nullptr);
        pool.dealocate(order);
    }

    EXPECT_EQ(pool.avaiable(), std::size_t{100});
}

TEST(OrderPoolTest, ConsecutiveAllocationsReturnDistinctSlots) {
    matching::OrderPool pool(3);

    matching::Order* first = pool.allocate();
    matching::Order* second = pool.allocate();
    matching::Order* third = pool.allocate();

    EXPECT_NE(first, nullptr);
    EXPECT_NE(second, nullptr);
    EXPECT_NE(third, nullptr);
    EXPECT_NE(first, second);
    EXPECT_NE(first, third);
    EXPECT_NE(second, third);
}

TEST(OrderPoolTest, ReusedSlotIsValueInitialized) {
    matching::OrderPool pool(1);

    matching::Order* order = pool.allocate();
    order->quantity = 99;
    order->id = 42;
    pool.dealocate(order);

    matching::Order* reused = pool.allocate();

    ASSERT_EQ(reused, order);
    EXPECT_EQ(reused->quantity, 0u);
    EXPECT_EQ(reused->id, 0u);
}

TEST(OrderPoolTest, ZeroCapacityPoolNeverAllocates) {
    matching::OrderPool pool(0);

    EXPECT_EQ(pool.capacity(), std::size_t{0});
    EXPECT_EQ(pool.avaiable(), std::size_t{0});
    EXPECT_EQ(pool.allocate(), nullptr);
}

TEST(OrderPoolTest, CapacityReportsRequestedSize) {
    matching::OrderPool pool(16);

    EXPECT_EQ(pool.capacity(), std::size_t{16});
    EXPECT_EQ(pool.avaiable(), std::size_t{16});
}

TEST(OrderPoolTest, DoubleDealocateIsNoop) {
    matching::OrderPool pool(2);
    matching::Order* order = pool.allocate();

    pool.dealocate(order);
    pool.dealocate(order);

    EXPECT_EQ(pool.avaiable(), std::size_t{2});
    EXPECT_EQ(pool.inUse(), std::size_t{0});

    matching::Order* first = pool.allocate();
    matching::Order* second = pool.allocate();

    EXPECT_NE(first, nullptr);
    EXPECT_NE(second, nullptr);
    EXPECT_NE(first, second);
}

TEST(OrderPoolTest, DealocateForeignPointerIsNoop) {
    matching::OrderPool pool(2);
    matching::Order foreign{};
    matching::Order* order = pool.allocate();

    pool.dealocate(&foreign);

    EXPECT_EQ(pool.avaiable(), std::size_t{1});
    EXPECT_EQ(pool.inUse(), std::size_t{1});

    pool.dealocate(order);

    EXPECT_EQ(pool.avaiable(), std::size_t{2});
    EXPECT_EQ(pool.inUse(), std::size_t{0});

    matching::Order* first = pool.allocate();
    matching::Order* second = pool.allocate();

    EXPECT_NE(first, nullptr);
    EXPECT_NE(second, nullptr);
    EXPECT_NE(first, &foreign);
    EXPECT_NE(second, &foreign);
}

} // namespace
