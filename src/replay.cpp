#include "lob/order_book.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct Options {
    std::string input_path;
    std::string trades_path;
    std::string snapshots_path;
    std::size_t snapshot_every = 0;
};

struct Event {
    lob::Timestamp timestamp = 0;
    std::string action;
    lob::OrderId id = 0;
    std::string side;
    std::string price;
    std::string quantity;
};

std::string trim(std::string text) {
    const auto first = std::find_if_not(text.begin(), text.end(), [](unsigned char ch) {
        return std::isspace(ch);
    });
    const auto last = std::find_if_not(text.rbegin(), text.rend(), [](unsigned char ch) {
        return std::isspace(ch);
    }).base();
    if (first >= last) {
        return "";
    }
    return std::string(first, last);
}

std::string upper(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) {
        return static_cast<char>(std::toupper(ch));
    });
    return text;
}

std::vector<std::string> split_csv(const std::string& line) {
    std::vector<std::string> fields;
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, ',')) {
        fields.push_back(trim(field));
    }
    while (fields.size() < 6) {
        fields.push_back("");
    }
    return fields;
}

bool parse_event(const std::string& line, Event& event) {
    const auto stripped = trim(line);
    if (stripped.empty() || stripped[0] == '#') {
        return false;
    }

    const auto fields = split_csv(stripped);
    if (fields[0] == "ts" || fields[0] == "timestamp") {
        return false;
    }
    if (fields.size() < 6) {
        throw std::runtime_error("expected 6 CSV fields: ts,action,id,side,price,qty");
    }

    event.timestamp = static_cast<lob::Timestamp>(std::stoull(fields[0]));
    event.action = upper(fields[1]);
    event.id = static_cast<lob::OrderId>(std::stoull(fields[2]));
    event.side = upper(fields[3]);
    event.price = fields[4];
    event.quantity = fields[5];
    return true;
}

void usage(const char* argv0) {
    std::cerr
        << "Usage: " << argv0 << " orders.csv [--trades path] [--snapshots path] [--snapshot-every n]\n"
        << "\n"
        << "CSV columns: ts,action,id,side,price,qty\n"
        << "Actions: LIMIT, MARKET, CANCEL\n";
}

Options parse_options(int argc, char** argv) {
    Options options;
    if (argc < 2) {
        usage(argv[0]);
        std::exit(2);
    }

    options.input_path = argv[1];
    for (int i = 2; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--trades" && i + 1 < argc) {
            options.trades_path = argv[++i];
        } else if (arg == "--snapshots" && i + 1 < argc) {
            options.snapshots_path = argv[++i];
        } else if (arg == "--snapshot-every" && i + 1 < argc) {
            options.snapshot_every = static_cast<std::size_t>(std::stoull(argv[++i]));
        } else {
            usage(argv[0]);
            std::exit(2);
        }
    }

    return options;
}

std::string price_or_empty(const std::optional<lob::BookLevel>& level) {
    if (!level) {
        return "";
    }
    return std::to_string(level->price);
}

std::string qty_or_empty(const std::optional<lob::BookLevel>& level) {
    if (!level) {
        return "";
    }
    return std::to_string(level->quantity);
}

void write_snapshot(std::ostream& out, lob::Timestamp timestamp, const lob::OrderBook& book) {
    const auto shot = book.snapshot();
    out << timestamp << ','
        << price_or_empty(shot.best_bid) << ','
        << qty_or_empty(shot.best_bid) << ','
        << price_or_empty(shot.best_ask) << ','
        << qty_or_empty(shot.best_ask) << ',';

    if (shot.best_bid && shot.best_ask) {
        const auto spread = shot.best_ask->price - shot.best_bid->price;
        const auto mid2 = shot.best_ask->price + shot.best_bid->price;
        out << spread << ',' << mid2 / 2.0;
    } else {
        out << ',';
    }
    out << ',' << shot.live_orders << '\n';
}

}  // namespace

int main(int argc, char** argv) {
    try {
        const auto options = parse_options(argc, argv);
        std::ifstream input(options.input_path);
        if (!input) {
            throw std::runtime_error("could not open input file: " + options.input_path);
        }

        std::ofstream trades_file;
        std::ostream* trades_out = &std::cout;
        if (!options.trades_path.empty()) {
            trades_file.open(options.trades_path);
            if (!trades_file) {
                throw std::runtime_error("could not open trades output: " + options.trades_path);
            }
            trades_out = &trades_file;
        }

        std::ofstream snapshots_file;
        std::ostream* snapshots_out = nullptr;
        if (!options.snapshots_path.empty()) {
            snapshots_file.open(options.snapshots_path);
            if (!snapshots_file) {
                throw std::runtime_error("could not open snapshots output: " + options.snapshots_path);
            }
            snapshots_out = &snapshots_file;
        }

        lob::OrderBook book("SIM");
        *trades_out << "ts,aggressing_id,resting_id,side,price,qty\n";
        if (snapshots_out != nullptr) {
            *snapshots_out << "ts,best_bid,best_bid_qty,best_ask,best_ask_qty,spread,mid,live_orders\n";
        }

        std::string line;
        std::size_t event_count = 0;
        lob::Timestamp last_ts = 0;

        while (std::getline(input, line)) {
            Event event;
            if (!parse_event(line, event)) {
                continue;
            }
            ++event_count;
            last_ts = event.timestamp;

            std::vector<lob::Trade> trades;
            if (event.action == "LIMIT") {
                trades = book.add_limit(
                    event.id,
                    lob::parse_side(event.side),
                    static_cast<lob::Price>(std::stoll(event.price)),
                    static_cast<lob::Quantity>(std::stoll(event.quantity)),
                    event.timestamp
                );
            } else if (event.action == "MARKET") {
                trades = book.add_market(
                    event.id,
                    lob::parse_side(event.side),
                    static_cast<lob::Quantity>(std::stoll(event.quantity)),
                    event.timestamp
                );
            } else if (event.action == "CANCEL") {
                book.cancel(event.id);
            } else {
                throw std::runtime_error("unknown action: " + event.action);
            }

            for (const auto& trade : trades) {
                *trades_out << trade.timestamp << ','
                            << trade.aggressing_id << ','
                            << trade.resting_id << ','
                            << lob::side_to_string(trade.aggressor_side) << ','
                            << trade.price << ','
                            << trade.quantity << '\n';
            }

            if (snapshots_out != nullptr && options.snapshot_every > 0 && event_count % options.snapshot_every == 0) {
                write_snapshot(*snapshots_out, event.timestamp, book);
            }
        }

        if (snapshots_out != nullptr && options.snapshot_every == 0) {
            write_snapshot(*snapshots_out, last_ts, book);
        }

        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "replay error: " << ex.what() << '\n';
        return 1;
    }
}
