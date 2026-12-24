#pragma once

#include "matching/book/order_book.hpp"
#include <sstream>
#include <stdexcept>
namespace matching {

inline void check_invariants(const OrderBook& book) {
    if (book.is_crossed()) throw std::runtime_error("INVARIANT: book is crossed at rest");

    if (book.resting_count() != book.id_index_size()) {
        std::ostringstream oss;
        oss << "INVARIANT: id_index size " << book.id_index_size() << " != resting count "
            << book.resting_count();
        throw std::runtime_error(oss.str());
    }
}
} // namespace matching
