#include "matching/engine/matching_engine.hpp"
#include "matching/book/order_book.hpp"
#include "matching/event/event.hpp"
#include <type_traits>
#include <variant>

matching::MatchingEngine::MatchingEngine(std::size_t capacity, EventSink sink)
    : book_(capacity), sink_(std::move(sink)) {}

void matching::MatchingEngine::process(const Command& command) {
    std::visit(
        [this](const auto& cmd) {
            using T = std::decay_t<decltype(cmd)>;
            if constexpr (std::is_same_v<T, NewOrder>) on_new_order(cmd);
            else if constexpr (std::is_same_v<T, CancelOrder>) on_cancel(cmd);
            else if constexpr (std::is_same_v<T, ModifyOrder>) on_modify(cmd);
        },
        command);
}

void matching::MatchingEngine::on_new_order(const NewOrder& cmd) {
    MatchingResult result = book_.add_limit(cmd.id, cmd.price, cmd.quantity, cmd.side);

    for (Trade t : result.trade) {
        t.trader_id = next_trade_id_++;
        t.timestamp = cmd.timestamp;
        sink_(Event{std::move(t)});
    }

    for (OrderUpdate u : result.updates) {
        u.timestamp = cmd.timestamp;
        sink_(Event{std::move(u)});
    }
}

void matching::MatchingEngine::on_cancel(const CancelOrder& cmd) {
    MatchingResult result = book_.cancel(cmd.id);

    for (Trade t : result.trade) {
        t.trader_id = next_trade_id_++;
        t.timestamp = cmd.timestamp;
        sink_(Event{std::move(t)});
    }

    for (OrderUpdate u : result.updates) {
        u.timestamp = cmd.timestamp;
        sink_(Event{std::move(u)});
    }
}

void matching::MatchingEngine::on_modify(const ModifyOrder& cmd) {
    MatchingResult result = book_.modify(cmd.id, cmd.new_price, cmd.new_quantity);

    for (Trade t : result.trade) {
        t.trader_id = next_trade_id_++;
        t.timestamp = cmd.timestamp;
        sink_(Event{std::move(t)});
    }

    for (OrderUpdate u : result.updates) {
        u.timestamp = cmd.timestamp;
        sink_(Event{std::move(u)});
    }
}
