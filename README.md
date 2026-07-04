# quant-lob-lab

A compact limit order book and matching engine written in C++17, with a replay
tool, deterministic benchmark, and a small Python backtester built on top-of-book
snapshots.

I built it as a practical quant-dev style project: not a trading system, but a
clean piece of market infrastructure that is easy to explain in interviews.

## What It Does

- Maintains separate bid and ask books.
- Matches limit and market orders using price-time priority.
- Supports partial fills and order cancellation by id.
- Replays order-flow CSV files and writes trades plus top-of-book snapshots.
- Benchmarks a deterministic mixed workload of limit, market, and cancel events.
- Runs a simple market-making backtest from replay snapshots.

## Project Layout

```text
include/lob/        public C++ headers
src/                matching engine, replay CLI, benchmark
tests/              assert-based C++ tests
tools/              Python data generation and backtest scripts
data/               small hand-written sample order stream
docs/               implementation notes
```

## Build

This project uses only a C++17 compiler, `make`, and Python 3.

```bash
make
```

## Run The Tests

```bash
make test
```

Expected output:

```text
all order book tests passed
```

## Replay A Small Order Stream

```bash
mkdir -p out
./build/lob_replay data/sample_orders.csv \
  --trades out/trades.csv \
  --snapshots out/snapshots.csv \
  --snapshot-every 1
```

Trade output format:

```text
ts,aggressing_id,resting_id,side,price,qty
```

Snapshot output format:

```text
ts,best_bid,best_bid_qty,best_ask,best_ask_qty,spread,mid,live_orders
```

## Generate A Larger Stream

```bash
python3 tools/generate_order_flow.py data/generated_50k.csv --events 50000 --seed 7
./build/lob_replay data/generated_50k.csv \
  --trades out/generated_trades.csv \
  --snapshots out/generated_snapshots.csv \
  --snapshot-every 10
```

The generator is deterministic for a given seed, so benchmark and backtest runs
are reproducible.

## Benchmark

```bash
./build/lob_bench --events 250000 --seed 42
```

The benchmark prints throughput, average nanoseconds per event, live order count,
and the final top of book. It is meant for comparing code changes on the same
machine, not for making production latency claims.

## Backtest

Run the tiny market-making model on replay snapshots:

```bash
python3 tools/backtest_market_maker.py out/generated_snapshots.csv \
  --output out/backtest_report.txt \
  --trades out/backtest_fills.csv
```

The fill model is intentionally cautious. It only assumes a quote filled when
the next observed mid-price moves through the quote. That keeps the backtest
honest enough for a project while avoiding fake precision about queue position.

## Design Notes

The book uses:

- `std::map` for sorted bid and ask price levels
- `std::list` for FIFO order queues inside each price level
- `std::unordered_map` from order id to list iterator for cancellation
- integer price ticks instead of floating point prices

See [docs/latency_notes.md](docs/latency_notes.md) for complexity notes and
future improvements.

See [docs/sample_run.md](docs/sample_run.md) for one complete local run with
test, benchmark, replay, and backtest output.

## CSV Input Format

```text
ts,action,id,side,price,qty
1,LIMIT,1,B,10000,10
2,LIMIT,2,S,10010,5
3,MARKET,3,B,,2
4,CANCEL,1,,,
```

Actions:

- `LIMIT`: requires side, price, and quantity
- `MARKET`: requires side and quantity
- `CANCEL`: requires id only

Sides:

- `B`: buy
- `S`: sell

## Good Interview Talking Points

- Why integer ticks are safer than doubles for prices.
- Why a cancel index is necessary.
- Why market data replay should be separated from matching logic.
- What the benchmark includes and what it leaves out.
- How to improve the design for a known tick range using a price ladder.
