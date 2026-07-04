# Sample Run

These numbers are from a local run on Jul 5, 2026. Treat them as a sanity check,
not a claim about production matching-engine latency.

## Build And Tests

```bash
make
make test
```

Output:

```text
all order book tests passed
```

## Small Replay And Backtest

```bash
make example
```

Backtest output:

```text
market-making backtest
----------------------
snapshots=18
quoted_snapshots=17
fills=4
buy_fills=2
sell_fills=2
final_inventory=0
cash_ticks=-2
mark_price=10003.50
final_equity_ticks=-2.00
average_spread_ticks=6.56
max_drawdown_ticks=-8.50
```

## Deterministic Benchmark

Command:

```bash
./build/lob_bench --events 100000 --seed 42
```

Output:

```text
events=100000
seed=42
trades=81082
successful_cancels=1472
live_orders=7362
elapsed_ms=23.9654
events_per_second=4.17269e+06
ns_per_event=239.654
best_bid=10009 x 2
best_ask=10011 x 36
```

## Larger Generated Flow

Commands:

```bash
python3 tools/generate_order_flow.py data/generated_10k.csv --events 10000 --seed 11
./build/lob_replay data/generated_10k.csv \
  --trades out/generated_trades.csv \
  --snapshots out/generated_snapshots.csv \
  --snapshot-every 10
python3 tools/backtest_market_maker.py out/generated_snapshots.csv \
  --output out/generated_backtest_report.txt \
  --trades out/generated_backtest_fills.csv
```

Backtest output:

```text
market-making backtest
----------------------
snapshots=1008
quoted_snapshots=933
fills=435
buy_fills=220
sell_fills=215
final_inventory=5
cash_ticks=-50831
mark_price=10030.00
final_equity_ticks=-681.00
average_spread_ticks=8.35
max_drawdown_ticks=-785.00
```
