#pragma once

#include "matching/core/types.hpp"

namespace matching {
  struct Trade{
    Price price;
    Quantity quantity;
    Id buyer_id;
    Id seller_id;
  };
}
