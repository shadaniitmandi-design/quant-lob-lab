# quant-lob-lab

Small C++ project where I tried to build a limit order book.

I made this because I wanted to understand what actually happens when buy and
sell orders are stored, matched, cancelled, and printed as trades.

This is only for learning. It is not a real trading system.

## What it does

- stores buy and sell limit orders
- matches crossing orders
- supports market orders
- supports cancelling by order id
- handles partial fills
- writes trades to a CSV file
- writes best bid / best ask snapshots
- has a small benchmark
- has a small Python script for a market-making check

## Main idea

For buy orders, the best price is the highest price.

For sell orders, the best price is the lowest price.

So I used:

- `std::map` for price levels
- `std::list` for orders at the same price
- `std::unordered_map` to find an order quickly when cancelling it

Prices are integers like `10000`, not floating point numbers. This avoids
rounding problems.

## Folder structure

```text
include/lob/   header files
src/           C++ files
tests/         small tests
tools/         Python helper scripts
data/          sample input
docs/          notes and sample run
```

## Build

```bash
make
```

## Test

```bash
make test
```

Expected:

```text
all order book tests passed
```

## Run sample input

```bash
make example
```

This reads:

```text
data/sample_orders.csv
```

and writes files inside:

```text
out/
```

## Input format

```text
ts,action,id,side,price,qty
1,LIMIT,1,B,10000,10
2,LIMIT,2,S,10010,5
3,MARKET,3,B,,2
4,CANCEL,1,,,
```

Meaning:

- `B` means buy
- `S` means sell
- `LIMIT` means an order with a price
- `MARKET` means take whatever is available
- `CANCEL` means remove an order

## Manual replay

```bash
mkdir -p out
./build/lob_replay data/sample_orders.csv \
  --trades out/trades.csv \
  --snapshots out/snapshots.csv \
  --snapshot-every 1
```

## Generate bigger input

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

## Benchmark

```bash
./build/lob_bench --events 250000 --seed 42
```

The number changes from machine to machine, so I only use it to compare local
changes.

## Backtest script

```bash
python3 tools/backtest_market_maker.py out/generated_snapshots.csv \
  --output out/backtest_report.txt \
  --trades out/backtest_fills.csv
```

This script is also only a toy check.

## Files to read first

- `include/lob/types.hpp`
- `include/lob/order_book.hpp`
- `src/order_book.cpp`
- `tests/order_book_tests.cpp`
