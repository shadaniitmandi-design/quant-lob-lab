# quant-lob-lab

This is a small project I made to understand how a basic order book works.

I had heard terms like "limit order book", "matching engine", "market order",
"spread", and "price-time priority", but I wanted to actually code a simple
version instead of only reading about it.

This is not a real trading system. It is just a learning project.

## What This Project Does

The project keeps track of buy orders and sell orders.

For example:

- someone wants to buy at price 100
- someone wants to sell at price 99
- since 100 is greater than 99, the orders can match
- then a trade is created

The matching engine supports:

- limit orders
- market orders
- cancelling orders
- partial fills
- simple trade output
- snapshots of best bid and best ask
- a small benchmark
- a simple Python backtest script

## What I Used

Main code is in C++17.

I used:

- `std::map` to keep price levels sorted
- `std::list` to keep orders in FIFO order at the same price
- `std::unordered_map` to find and cancel an order quickly by order id
- Python scripts for generating data and doing a small backtest

I used integer prices like `10000` instead of floating point values because
prices should not have floating point rounding issues.

## Folder Structure

```text
include/lob/   header files
src/           C++ source files
tests/         basic tests
tools/         Python helper scripts
data/          sample input CSV
docs/          notes and sample run
```

## How To Build

You need a C++17 compiler, `make`, and Python 3.

```bash
make
```

## How To Run Tests

```bash
make test
```

Expected output:

```text
all order book tests passed
```

## Run A Small Example

```bash
make example
```

This reads `data/sample_orders.csv`, runs it through the matching engine, and
writes output files inside `out/`.

Some output files:

```text
out/trades.csv
out/snapshots.csv
out/backtest_report.txt
out/backtest_fills.csv
```

## Run The Replay Tool Manually

```bash
mkdir -p out
./build/lob_replay data/sample_orders.csv \
  --trades out/trades.csv \
  --snapshots out/snapshots.csv \
  --snapshot-every 1
```

The input CSV format is:

```text
ts,action,id,side,price,qty
1,LIMIT,1,B,10000,10
2,LIMIT,2,S,10010,5
3,MARKET,3,B,,2
4,CANCEL,1,,,
```

Here:

- `B` means buy
- `S` means sell
- `LIMIT` means order with a price
- `MARKET` means execute immediately against available orders
- `CANCEL` means remove an existing order

## Generate More Data

```bash
python3 tools/generate_order_flow.py data/generated_50k.csv --events 50000 --seed 7
```

Then replay it:

```bash
./build/lob_replay data/generated_50k.csv \
  --trades out/generated_trades.csv \
  --snapshots out/generated_snapshots.csv \
  --snapshot-every 10
```

## Run Benchmark

```bash
./build/lob_bench --events 250000 --seed 42
```

On my machine, a smaller benchmark run processed around 4 million events per
second. This is only a local synthetic benchmark, so I am not claiming this is
production-level performance.

## Backtest Script

There is a small Python script which reads snapshots and tries a very simple
market-making idea.

```bash
python3 tools/backtest_market_maker.py out/generated_snapshots.csv \
  --output out/backtest_report.txt \
  --trades out/backtest_fills.csv
```

This part is also only for learning. It is not a real trading strategy.

## What I Learned

While making this, I got a better idea of:

- how buy and sell orders sit in an order book
- how price-time priority works
- why cancellation needs a fast lookup
- why integer ticks are better than floating point prices
- how a simple matching engine can be tested
- how benchmark numbers should be explained carefully

## Files To Read First

If you are looking at the project for the first time, these are the useful files:

- `src/order_book.cpp`
- `include/lob/order_book.hpp`
- `tests/order_book_tests.cpp`
- `docs/latency_notes.md`
- `docs/sample_run.md`

## Note

I made this project mainly to learn systems programming and quant development
basics. It is intentionally small, so the code can be read and understood
without needing a huge setup.
