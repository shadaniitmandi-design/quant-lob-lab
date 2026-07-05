#pragma once

#include "lob/types.hpp"

#include <functional>
#include <list>
#include <map>
#include <unordered_map>
#include <vector>

namespace lob {

class OrderBook {
public:
    std::vector<Trade> add_limit(OrderId id, Side side, Price price, Quantity quantity, Timestamp timestamp);
    std::vector<Trade> add_market(OrderId id, Side side, Quantity quantity, Timestamp timestamp);
    bool cancel(OrderId id);

    BookSnapshot snapshot() const;
    std::size_t live_order_count() const;

private:
    struct Level {
        std::list<Order> orders;
        Quantity total_quantity = 0;
    };

    using BidLevels = std::map<Price, Level, std::greater<Price>>;
    using AskLevels = std::map<Price, Level, std::less<Price>>;
    using OrderIter = std::list<Order>::iterator;

    struct Location {
        Side side = Side::Buy;
        Price price = 0;
        OrderIter iter;
    };

    BidLevels bids_;
    AskLevels asks_;
    std::unordered_map<OrderId, Location> by_id_;

    void validate_new_order(OrderId id, Quantity quantity) const;
    void rest_order(Order order);
    bool crosses(Side incoming_side, Price incoming_price) const;
    std::vector<Trade> match(OrderId incoming_id, Side incoming_side, Price limit_price, Quantity& quantity, Timestamp timestamp);
};

}  // namespace lob
