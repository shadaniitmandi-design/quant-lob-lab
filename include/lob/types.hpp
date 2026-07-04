#pragma once

#include <cstdint>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace lob {

using OrderId = std::uint64_t;
using Price = std::int64_t;
using Quantity = std::int64_t;
using Timestamp = std::uint64_t;

enum class Side {
    Buy,
    Sell,
};

inline Side parse_side(const std::string& text) {
    if (text == "B" || text == "BUY" || text == "Buy" || text == "buy") {
        return Side::Buy;
    }
    if (text == "S" || text == "SELL" || text == "Sell" || text == "sell") {
        return Side::Sell;
    }
    throw std::invalid_argument("side must be B/BUY or S/SELL");
}

inline const char* side_to_string(Side side) {
    return side == Side::Buy ? "B" : "S";
}

struct Order {
    OrderId id = 0;
    Side side = Side::Buy;
    Price price = 0;
    Quantity quantity = 0;
    Timestamp timestamp = 0;
};

struct Trade {
    Timestamp timestamp = 0;
    OrderId resting_id = 0;
    OrderId aggressing_id = 0;
    Side aggressor_side = Side::Buy;
    Price price = 0;
    Quantity quantity = 0;
};

struct BookLevel {
    Price price = 0;
    Quantity quantity = 0;
    std::size_t order_count = 0;
};

struct BookSnapshot {
    std::optional<BookLevel> best_bid;
    std::optional<BookLevel> best_ask;
    std::size_t live_orders = 0;
};

}  // namespace lob
