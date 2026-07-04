CXX ?= c++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pedantic -Iinclude
BUILD_DIR := build

.PHONY: all test bench example clean

all: $(BUILD_DIR)/lob_replay $(BUILD_DIR)/lob_bench $(BUILD_DIR)/order_book_tests

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/order_book.o: src/order_book.cpp include/lob/order_book.hpp include/lob/types.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c src/order_book.cpp -o $@

$(BUILD_DIR)/lob_replay: src/replay.cpp $(BUILD_DIR)/order_book.o include/lob/order_book.hpp include/lob/types.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) src/replay.cpp $(BUILD_DIR)/order_book.o -o $@

$(BUILD_DIR)/lob_bench: src/benchmark.cpp $(BUILD_DIR)/order_book.o include/lob/order_book.hpp include/lob/types.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) src/benchmark.cpp $(BUILD_DIR)/order_book.o -o $@

$(BUILD_DIR)/order_book_tests: tests/order_book_tests.cpp $(BUILD_DIR)/order_book.o include/lob/order_book.hpp include/lob/types.hpp | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) tests/order_book_tests.cpp $(BUILD_DIR)/order_book.o -o $@

test: $(BUILD_DIR)/order_book_tests
	./$(BUILD_DIR)/order_book_tests

bench: $(BUILD_DIR)/lob_bench
	./$(BUILD_DIR)/lob_bench --events 250000

example: all
	mkdir -p out
	./$(BUILD_DIR)/lob_replay data/sample_orders.csv --trades out/trades.csv --snapshots out/snapshots.csv --snapshot-every 1
	python3 tools/backtest_market_maker.py out/snapshots.csv --output out/backtest_report.txt --trades out/backtest_fills.csv

clean:
	rm -rf $(BUILD_DIR) out/*.csv out/*.txt
