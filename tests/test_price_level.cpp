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
      ASSERT_EQ(priceLevel.head(), nullptr );
      ASSERT_EQ(priceLevel.tail(), nullptr );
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
      ASSERT_EQ(priceLevel.tail(), nullptr);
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
 }
