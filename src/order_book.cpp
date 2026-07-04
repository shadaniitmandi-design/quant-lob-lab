#include "lob/order_book.hpp"

#include <algorithm>
#include <limits>
#include <sstream>
#include <utility>

namespace lob {

OrderBook::OrderBook(std::string symbol) : symbol_(std::move(symbol)) {}

const std::string& OrderBook::symbol() const {
    return symbol_;
}

std::size_t OrderBook::live_order_count() const {
    return by_id_.size();
}

void OrderBook::validate_new_order(OrderId id, Quantity quantity) const {
    if (id == 0) {
        throw std::invalid_argument("order id must be non-zero");
    }
    if (quantity <= 0) {
        throw std::invalid_argument("quantity must be positive");
    }
    if (by_id_.find(id) != by_id_.end()) {
        std::ostringstream oss;
        oss << "duplicate order id: " << id;
        throw std::invalid_argument(oss.str());
    }
}

bool OrderBook::crosses(Side incoming_side, Price incoming_price) const {
    if (incoming_side == Side::Buy) {
        return !asks_.empty() && asks_.begin()->first <= incoming_price;
    }
    return !bids_.empty() && bids_.begin()->first >= incoming_price;
}

std::vector<Trade> OrderBook::match(
    OrderId incoming_id,
    Side incoming_side,
    Price limit_price,
    Quantity& quantity,
    Timestamp timestamp
) {
    std::vector<Trade> trades;

    while (quantity > 0 && crosses(incoming_side, limit_price)) {
        if (incoming_side == Side::Buy) {
            auto level_it = asks_.begin();
            auto& level = level_it->second;

            while (quantity > 0 && !level.orders.empty()) {
                auto resting_it = level.orders.begin();
                const Quantity fill = std::min(quantity, resting_it->quantity);

                trades.push_back(Trade{
                    timestamp,
                    resting_it->id,
                    incoming_id,
                    incoming_side,
                    level_it->first,
                    fill,
                });

                quantity -= fill;
                resting_it->quantity -= fill;
                level.total_quantity -= fill;

                if (resting_it->quantity == 0) {
                    by_id_.erase(resting_it->id);
                    level.orders.erase(resting_it);
                }
            }

            if (level.orders.empty()) {
                asks_.erase(level_it);
            }
        } else {
            auto level_it = bids_.begin();
            auto& level = level_it->second;

            while (quantity > 0 && !level.orders.empty()) {
                auto resting_it = level.orders.begin();
                const Quantity fill = std::min(quantity, resting_it->quantity);

                trades.push_back(Trade{
                    timestamp,
                    resting_it->id,
                    incoming_id,
                    incoming_side,
                    level_it->first,
                    fill,
                });

                quantity -= fill;
                resting_it->quantity -= fill;
                level.total_quantity -= fill;

                if (resting_it->quantity == 0) {
                    by_id_.erase(resting_it->id);
                    level.orders.erase(resting_it);
                }
            }

            if (level.orders.empty()) {
                bids_.erase(level_it);
            }
        }
    }

    return trades;
}

void OrderBook::rest_order(Order order) {
    if (order.side == Side::Buy) {
        auto& level = bids_[order.price];
        level.orders.push_back(order);
        auto it = std::prev(level.orders.end());
        level.total_quantity += order.quantity;
        by_id_[order.id] = Location{order.side, order.price, it};
    } else {
        auto& level = asks_[order.price];
        level.orders.push_back(order);
        auto it = std::prev(level.orders.end());
        level.total_quantity += order.quantity;
        by_id_[order.id] = Location{order.side, order.price, it};
    }
}

std::vector<Trade> OrderBook::add_limit(
    OrderId id,
    Side side,
    Price price,
    Quantity quantity,
    Timestamp timestamp
) {
    validate_new_order(id, quantity);
    if (price <= 0) {
        throw std::invalid_argument("limit price must be positive");
    }

    auto trades = match(id, side, price, quantity, timestamp);
    if (quantity > 0) {
        rest_order(Order{id, side, price, quantity, timestamp});
    }
    return trades;
}

std::vector<Trade> OrderBook::add_market(
    OrderId id,
    Side side,
    Quantity quantity,
    Timestamp timestamp
) {
    validate_new_order(id, quantity);
    const Price open_limit = side == Side::Buy ? std::numeric_limits<Price>::max() : 0;
    return match(id, side, open_limit, quantity, timestamp);
}

bool OrderBook::cancel(OrderId id) {
    auto location_it = by_id_.find(id);
    if (location_it == by_id_.end()) {
        return false;
    }

    const Location location = location_it->second;
    if (location.side == Side::Buy) {
        auto level_it = bids_.find(location.price);
        if (level_it != bids_.end()) {
            level_it->second.total_quantity -= location.iter->quantity;
            level_it->second.orders.erase(location.iter);
            if (level_it->second.orders.empty()) {
                bids_.erase(level_it);
            }
        }
    } else {
        auto level_it = asks_.find(location.price);
        if (level_it != asks_.end()) {
            level_it->second.total_quantity -= location.iter->quantity;
            level_it->second.orders.erase(location.iter);
            if (level_it->second.orders.empty()) {
                asks_.erase(level_it);
            }
        }
    }

    by_id_.erase(location_it);
    return true;
}

BookSnapshot OrderBook::snapshot() const {
    BookSnapshot shot;
    shot.live_orders = by_id_.size();

    if (!bids_.empty()) {
        const auto& [price, level] = *bids_.begin();
        shot.best_bid = BookLevel{price, level.total_quantity, level.orders.size()};
    }
    if (!asks_.empty()) {
        const auto& [price, level] = *asks_.begin();
        shot.best_ask = BookLevel{price, level.total_quantity, level.orders.size()};
    }

    return shot;
}

std::vector<BookLevel> OrderBook::levels(Side side, std::size_t depth) const {
    std::vector<BookLevel> out;
    out.reserve(depth);

    if (side == Side::Buy) {
        for (const auto& [price, level] : bids_) {
            if (out.size() == depth) {
                break;
            }
            out.push_back(BookLevel{price, level.total_quantity, level.orders.size()});
        }
    } else {
        for (const auto& [price, level] : asks_) {
            if (out.size() == depth) {
                break;
            }
            out.push_back(BookLevel{price, level.total_quantity, level.orders.size()});
        }
    }

    return out;
}

void OrderBook::clear() {
    bids_.clear();
    asks_.clear();
    by_id_.clear();
}

}  // namespace lob
