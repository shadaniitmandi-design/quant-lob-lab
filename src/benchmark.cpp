#include "lob/order_book.hpp"

#include <chrono>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace {

struct Options {
    std::size_t events = 250000;
    std::uint64_t seed = 42;
};

Options parse_options(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--events" && i + 1 < argc) {
            options.events = static_cast<std::size_t>(std::stoull(argv[++i]));
        } else if (arg == "--seed" && i + 1 < argc) {
            options.seed = static_cast<std::uint64_t>(std::stoull(argv[++i]));
        } else {
            std::cerr << "Usage: " << argv[0] << " [--events n] [--seed n]\n";
            std::exit(2);
        }
    }
    return options;
}

lob::Side random_side(std::mt19937_64& rng) {
    return (rng() & 1ULL) ? lob::Side::Buy : lob::Side::Sell;
}

}  // namespace

int main(int argc, char** argv) {
    const auto options = parse_options(argc, argv);

    lob::OrderBook book("BENCH");
    std::mt19937_64 rng(options.seed);
    std::uniform_int_distribution<int> qty_dist(1, 40);
    std::uniform_int_distribution<int> price_offset(-20, 20);
    std::uniform_int_distribution<int> op_dist(1, 100);

    lob::OrderId next_id = 1;
    std::vector<lob::OrderId> ids_seen;
    ids_seen.reserve(options.events + 2048);

    for (int i = 0; i < 1000; ++i) {
        const auto buy_price = static_cast<lob::Price>(10000 - (i % 50));
        const auto sell_price = static_cast<lob::Price>(10010 + (i % 50));
        book.add_limit(next_id, lob::Side::Buy, buy_price, qty_dist(rng), next_id);
        ids_seen.push_back(next_id++);
        book.add_limit(next_id, lob::Side::Sell, sell_price, qty_dist(rng), next_id);
        ids_seen.push_back(next_id++);
    }

    std::size_t trade_count = 0;
    std::size_t successful_cancels = 0;

    const auto started = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < options.events; ++i) {
        const int op = op_dist(rng);
        const auto timestamp = static_cast<lob::Timestamp>(i + 1);

        if (op <= 75) {
            const auto side = random_side(rng);
            const lob::Price price = 10005 + price_offset(rng);
            const auto qty = static_cast<lob::Quantity>(qty_dist(rng));
            auto trades = book.add_limit(next_id, side, price, qty, timestamp);
            trade_count += trades.size();
            ids_seen.push_back(next_id++);
        } else if (op <= 90) {
            const auto side = random_side(rng);
            const auto qty = static_cast<lob::Quantity>(qty_dist(rng));
            auto trades = book.add_market(next_id, side, qty, timestamp);
            trade_count += trades.size();
            ++next_id;
        } else if (!ids_seen.empty()) {
            const auto target = ids_seen[rng() % ids_seen.size()];
            if (book.cancel(target)) {
                ++successful_cancels;
            }
        }
    }
    const auto finished = std::chrono::steady_clock::now();

    const auto elapsed_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(finished - started).count();
    const double seconds = static_cast<double>(elapsed_ns) / 1'000'000'000.0;
    const double events_per_second = static_cast<double>(options.events) / seconds;
    const double ns_per_event = static_cast<double>(elapsed_ns) / static_cast<double>(options.events);
    const auto shot = book.snapshot();

    std::cout << "events=" << options.events << '\n'
              << "seed=" << options.seed << '\n'
              << "trades=" << trade_count << '\n'
              << "successful_cancels=" << successful_cancels << '\n'
              << "live_orders=" << shot.live_orders << '\n'
              << "elapsed_ms=" << seconds * 1000.0 << '\n'
              << "events_per_second=" << events_per_second << '\n'
              << "ns_per_event=" << ns_per_event << '\n';

    if (shot.best_bid) {
        std::cout << "best_bid=" << shot.best_bid->price << " x " << shot.best_bid->quantity << '\n';
    }
    if (shot.best_ask) {
        std::cout << "best_ask=" << shot.best_ask->price << " x " << shot.best_ask->quantity << '\n';
    }

    return 0;
}
