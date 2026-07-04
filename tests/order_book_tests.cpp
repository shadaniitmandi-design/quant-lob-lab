#include "lob/order_book.hpp"

#include <cassert>
#include <iostream>
#include <stdexcept>

namespace {

void crossing_limit_trades_at_resting_price() {
    lob::OrderBook book;
    book.add_limit(1, lob::Side::Sell, 101, 10, 1);

    const auto trades = book.add_limit(2, lob::Side::Buy, 105, 4, 2);

    assert(trades.size() == 1);
    assert(trades[0].resting_id == 1);
    assert(trades[0].aggressing_id == 2);
    assert(trades[0].price == 101);
    assert(trades[0].quantity == 4);

    const auto shot = book.snapshot();
    assert(!shot.best_bid);
    assert(shot.best_ask);
    assert(shot.best_ask->price == 101);
    assert(shot.best_ask->quantity == 6);
}

void partial_fill_then_rest() {
    lob::OrderBook book;
    book.add_limit(1, lob::Side::Sell, 101, 3, 1);

    const auto trades = book.add_limit(2, lob::Side::Buy, 102, 10, 2);

    assert(trades.size() == 1);
    assert(trades[0].quantity == 3);

    const auto shot = book.snapshot();
    assert(shot.best_bid);
    assert(!shot.best_ask);
    assert(shot.best_bid->price == 102);
    assert(shot.best_bid->quantity == 7);
}

void price_time_priority_is_fifo_inside_level() {
    lob::OrderBook book;
    book.add_limit(1, lob::Side::Sell, 100, 5, 1);
    book.add_limit(2, lob::Side::Sell, 100, 5, 2);
    book.add_limit(3, lob::Side::Sell, 99, 5, 3);

    const auto trades = book.add_market(4, lob::Side::Buy, 12, 4);

    assert(trades.size() == 3);
    assert(trades[0].resting_id == 3);
    assert(trades[0].price == 99);
    assert(trades[1].resting_id == 1);
    assert(trades[1].price == 100);
    assert(trades[2].resting_id == 2);
    assert(trades[2].price == 100);
    assert(trades[2].quantity == 2);
}

void cancel_removes_order_and_level() {
    lob::OrderBook book;
    book.add_limit(1, lob::Side::Buy, 100, 10, 1);
    book.add_limit(2, lob::Side::Buy, 99, 5, 2);

    assert(book.cancel(1));
    assert(!book.cancel(1));

    const auto shot = book.snapshot();
    assert(shot.best_bid);
    assert(shot.best_bid->price == 99);
    assert(shot.best_bid->quantity == 5);
}

void market_order_sweeps_multiple_levels() {
    lob::OrderBook book;
    book.add_limit(1, lob::Side::Buy, 100, 4, 1);
    book.add_limit(2, lob::Side::Buy, 99, 6, 2);

    const auto trades = book.add_market(3, lob::Side::Sell, 7, 3);

    assert(trades.size() == 2);
    assert(trades[0].resting_id == 1);
    assert(trades[0].price == 100);
    assert(trades[0].quantity == 4);
    assert(trades[1].resting_id == 2);
    assert(trades[1].price == 99);
    assert(trades[1].quantity == 3);

    const auto shot = book.snapshot();
    assert(shot.best_bid);
    assert(shot.best_bid->price == 99);
    assert(shot.best_bid->quantity == 3);
}

void duplicate_id_is_rejected() {
    lob::OrderBook book;
    book.add_limit(1, lob::Side::Buy, 100, 10, 1);

    bool threw = false;
    try {
        book.add_limit(1, lob::Side::Sell, 101, 10, 2);
    } catch (const std::invalid_argument&) {
        threw = true;
    }

    assert(threw);
}

}  // namespace

int main() {
    crossing_limit_trades_at_resting_price();
    partial_fill_then_rest();
    price_time_priority_is_fifo_inside_level();
    cancel_removes_order_and_level();
    market_order_sweeps_multiple_levels();
    duplicate_id_is_rejected();

    std::cout << "all order book tests passed\n";
    return 0;
}
