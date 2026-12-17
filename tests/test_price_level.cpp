#include "matching/book/price_level.hpp"
#include "matching/core/order.hpp"
#include <gtest/gtest.h>

namespace {
  TEST(PriceLevelTest,  EmptyLevel){
      matching::PriceLevel priceLevel = matching::PriceLevel(1);

      ASSERT_EQ(priceLevel.price(), 1);
      ASSERT_EQ(priceLevel.size(), 0);
      ASSERT_EQ(priceLevel.empty(), true);
      ASSERT_EQ(priceLevel.quantity(), 0);
      ASSERT_EQ(priceLevel.head(), nullptr);
      ASSERT_EQ(priceLevel.tail(), nullptr);
  }

  TEST(PriceLevelTest, PushBackCheck){
      matching::PriceLevel priceLevel = matching::PriceLevel(1);

      matching::Order a{}, b{}, c{};

      a.quantity = 10;
      b.quantity = 20;
      c.quantity = 30;

      priceLevel.push_back(&a);
      priceLevel.push_back(&b);
      priceLevel.push_back(&c);

      ASSERT_EQ(priceLevel.size(), 3);
      ASSERT_EQ(priceLevel.head(), &a);
      ASSERT_EQ(priceLevel.tail(), &c);
      ASSERT_EQ(priceLevel.quantity(), 60);
  }

  TEST(PriceLevelTest, FullRemoveCheck){
      matching::PriceLevel priceLevel = matching::PriceLevel(1);

      matching::Order a{}, b{}, c{};

      priceLevel.push_back(&a); priceLevel.push_back(&b); priceLevel.push_back(&c);

      ASSERT_EQ(priceLevel.size(), 3);
      ASSERT_EQ(priceLevel.head(), &a);
      ASSERT_EQ(priceLevel.tail(), &c);

      priceLevel.remove(&a); priceLevel.remove(&b); priceLevel.remove(&c);

      ASSERT_EQ(priceLevel.size(), 0);
      ASSERT_EQ(priceLevel.head(), nullptr);
      ASSERT_EQ(priceLevel.tail(), nullptr);
  }

  TEST(PriceLevelTest, PartialRemoveCheck){
      matching::PriceLevel priceLevel = matching::PriceLevel(1);

      matching::Order a{}, b{}, c{};

      a.quantity = 10;
      b.quantity = 20;
      c.quantity = 30;

      priceLevel.push_back(&a);
      priceLevel.push_back(&b);
      priceLevel.push_back(&c);

      priceLevel.remove(&a);

      ASSERT_EQ(priceLevel.size(), 2);
      ASSERT_EQ(priceLevel.head(), &b);
      ASSERT_EQ(priceLevel.tail(), &c);
      ASSERT_EQ(priceLevel.quantity(), 50);

      priceLevel.remove(&c);

      ASSERT_EQ(priceLevel.size(), 1);
      ASSERT_EQ(priceLevel.head(), &b);
      ASSERT_EQ(priceLevel.tail(), &b);
      ASSERT_EQ(priceLevel.quantity(), 20);
  }

  TEST(PriceLevelTest, TotalQuantityCheck){
      matching::PriceLevel priceLevel = matching::PriceLevel(1);

      matching::Order a{}, b{}, c{};

      a.quantity = 10;
      a.filled = 4;
      b.quantity = 20;
      b.filled = 20;
      c.quantity = 30;

      priceLevel.push_back(&a);
      priceLevel.push_back(&b);
      priceLevel.push_back(&c);

      ASSERT_EQ(priceLevel.size(), 3);
      ASSERT_EQ(priceLevel.quantity(), 36);

     priceLevel.remove(&c);
     ASSERT_EQ(priceLevel.size(), 2);
     ASSERT_EQ(priceLevel.quantity(), 6);
  }

  TEST(PriceLevelTest, DefaultConstructedIsEmptyAtPriceZero){
      matching::PriceLevel priceLevel;

      ASSERT_EQ(priceLevel.price(), 0);
      ASSERT_EQ(priceLevel.empty(), true);
      ASSERT_EQ(priceLevel.size(), 0);
      ASSERT_EQ(priceLevel.quantity(), 0);
      ASSERT_EQ(priceLevel.head(), nullptr);
      ASSERT_EQ(priceLevel.tail(), nullptr);
  }

  TEST(PriceLevelTest, PushBackLinksNeighbours){
      matching::PriceLevel priceLevel(1);
      matching::Order a{}, b{}, c{};

      priceLevel.push_back(&a);
      ASSERT_EQ(a.prev, nullptr);
      ASSERT_EQ(a.next, nullptr);
      ASSERT_EQ(priceLevel.head(), &a);
      ASSERT_EQ(priceLevel.tail(), &a);

      priceLevel.push_back(&b);
      priceLevel.push_back(&c);

      ASSERT_EQ(a.prev, nullptr);
      ASSERT_EQ(a.next, &b);
      ASSERT_EQ(b.prev, &a);
      ASSERT_EQ(b.next, &c);
      ASSERT_EQ(c.prev, &b);
      ASSERT_EQ(c.next, nullptr);
  }

  TEST(PriceLevelTest, PopFrontOnEmptyReturnsNullptr){
      matching::PriceLevel priceLevel(1);

      ASSERT_EQ(priceLevel.pop_front(), nullptr);
      ASSERT_EQ(priceLevel.size(), 0);
      ASSERT_EQ(priceLevel.quantity(), 0);
      ASSERT_EQ(priceLevel.empty(), true);
  }

  TEST(PriceLevelTest, PopFrontReturnsHeadAndUpdatesLevel){
      matching::PriceLevel priceLevel(1);
      matching::Order a{}, b{}, c{};

      a.quantity = 10;
      b.quantity = 20;
      c.quantity = 30;

      priceLevel.push_back(&a);
      priceLevel.push_back(&b);
      priceLevel.push_back(&c);

      ASSERT_EQ(priceLevel.pop_front(), &a);
      ASSERT_EQ(a.prev, nullptr);
      ASSERT_EQ(a.next, nullptr);
      ASSERT_EQ(priceLevel.head(), &b);
      ASSERT_EQ(priceLevel.tail(), &c);
      ASSERT_EQ(priceLevel.size(), 2);
      ASSERT_EQ(priceLevel.quantity(), 50);

      ASSERT_EQ(priceLevel.pop_front(), &b);
      ASSERT_EQ(priceLevel.head(), &c);
      ASSERT_EQ(priceLevel.tail(), &c);
      ASSERT_EQ(priceLevel.size(), 1);
      ASSERT_EQ(priceLevel.quantity(), 30);

      ASSERT_EQ(priceLevel.pop_front(), &c);
      ASSERT_EQ(priceLevel.head(), nullptr);
      ASSERT_EQ(priceLevel.tail(), nullptr);
      ASSERT_EQ(priceLevel.size(), 0);
      ASSERT_EQ(priceLevel.quantity(), 0);
      ASSERT_EQ(priceLevel.empty(), true);

      ASSERT_EQ(priceLevel.pop_front(), nullptr);
  }

  TEST(PriceLevelTest, RemoveMiddleNodeRelinksNeighbours){
      matching::PriceLevel priceLevel(1);
      matching::Order a{}, b{}, c{};

      a.quantity = 10;
      b.quantity = 20;
      c.quantity = 30;

      priceLevel.push_back(&a);
      priceLevel.push_back(&b);
      priceLevel.push_back(&c);

      priceLevel.remove(&b);

      ASSERT_EQ(b.prev, nullptr);
      ASSERT_EQ(b.next, nullptr);
      ASSERT_EQ(a.next, &c);
      ASSERT_EQ(c.prev, &a);
      ASSERT_EQ(priceLevel.head(), &a);
      ASSERT_EQ(priceLevel.tail(), &c);
      ASSERT_EQ(priceLevel.size(), 2);
      ASSERT_EQ(priceLevel.quantity(), 40);
  }

  TEST(PriceLevelTest, RemovedOrderCanBePushedAgain){
      matching::PriceLevel priceLevel(1);
      matching::Order a{}, b{};

      a.quantity = 10;
      b.quantity = 20;

      priceLevel.push_back(&a);
      priceLevel.push_back(&b);
      priceLevel.remove(&a);

      priceLevel.push_back(&a);

      ASSERT_EQ(priceLevel.size(), 2);
      ASSERT_EQ(priceLevel.quantity(), 30);
      ASSERT_EQ(priceLevel.head(), &b);
      ASSERT_EQ(priceLevel.tail(), &a);
      ASSERT_EQ(b.next, &a);
      ASSERT_EQ(a.prev, &b);
      ASSERT_EQ(a.next, nullptr);
  }

  TEST(PriceLevelTest, PushBackNullptrIsNoop){
      matching::PriceLevel priceLevel(1);
      matching::Order a{};
      a.quantity = 10;

      priceLevel.push_back(&a);
      priceLevel.push_back(nullptr);

      ASSERT_EQ(priceLevel.size(), 1);
      ASSERT_EQ(priceLevel.quantity(), 10);
      ASSERT_EQ(priceLevel.head(), &a);
      ASSERT_EQ(priceLevel.tail(), &a);
      ASSERT_EQ(a.next, nullptr);
  }

  TEST(PriceLevelTest, RemoveNullptrIsNoop){
      matching::PriceLevel priceLevel(1);
      matching::Order a{}, b{};
      a.quantity = 10;
      b.quantity = 20;

      priceLevel.push_back(&a);
      priceLevel.push_back(&b);

      priceLevel.remove(nullptr);

      ASSERT_EQ(priceLevel.size(), 2);
      ASSERT_EQ(priceLevel.quantity(), 30);
      ASSERT_EQ(priceLevel.head(), &a);
      ASSERT_EQ(priceLevel.tail(), &b);
      ASSERT_EQ(a.next, &b);
      ASSERT_EQ(b.prev, &a);
  }
 }
