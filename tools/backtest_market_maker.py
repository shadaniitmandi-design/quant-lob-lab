#!/usr/bin/env python3
"""Tiny market-making backtest on top-of-book snapshots.

This is intentionally conservative. It does not pretend to know queue position.
It only assumes a fill when the next observed mid-price moves through the quote.
"""

from __future__ import annotations

import argparse
import csv
from dataclasses import dataclass
from pathlib import Path
from statistics import mean


@dataclass(frozen=True)
class Snapshot:
    ts: int
    bid: int
    ask: int
    spread: int
    mid: float


@dataclass
class Fill:
    ts: int
    side: str
    price: int
    qty: int
    inventory_after: int
    cash_after: int


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Backtest a simple top-of-book market maker.")
    parser.add_argument("snapshots", help="CSV produced by lob_replay --snapshots")
    parser.add_argument("--lot", type=int, default=1, help="quote size per fill")
    parser.add_argument("--max-inventory", type=int, default=12, help="absolute inventory cap")
    parser.add_argument("--min-spread", type=int, default=2, help="minimum spread required to quote")
    parser.add_argument("--output", help="write a text report")
    parser.add_argument("--trades", help="write fills as CSV")
    return parser.parse_args()


def load_snapshots(path: str) -> list[Snapshot]:
    rows: list[Snapshot] = []
    with open(path, newline="") as f:
        for row in csv.DictReader(f):
            if not row["best_bid"] or not row["best_ask"]:
                continue
            rows.append(
                Snapshot(
                    ts=int(row["ts"]),
                    bid=int(row["best_bid"]),
                    ask=int(row["best_ask"]),
                    spread=int(row["spread"]),
                    mid=float(row["mid"]),
                )
            )
    return rows


def backtest(rows: list[Snapshot], lot: int, max_inventory: int, min_spread: int) -> tuple[str, list[Fill]]:
    if len(rows) < 2:
        raise ValueError("need at least two snapshots with both bid and ask")

    cash = 0
    inventory = 0
    fills: list[Fill] = []
    equity_curve: list[float] = []
    quoted = 0

    for current, nxt in zip(rows, rows[1:]):
        if current.spread < min_spread:
            equity_curve.append(cash + inventory * current.mid)
            continue

        quoted += 1

        if nxt.mid <= current.bid and inventory + lot <= max_inventory:
            cash -= current.bid * lot
            inventory += lot
            fills.append(Fill(nxt.ts, "BUY", current.bid, lot, inventory, cash))

        if nxt.mid >= current.ask and inventory - lot >= -max_inventory:
            cash += current.ask * lot
            inventory -= lot
            fills.append(Fill(nxt.ts, "SELL", current.ask, lot, inventory, cash))

        equity_curve.append(cash + inventory * current.mid)

    final_mid = rows[-1].mid
    final_equity = cash + inventory * final_mid
    peak = equity_curve[0] if equity_curve else final_equity
    max_drawdown = 0.0
    for equity in equity_curve:
        peak = max(peak, equity)
        max_drawdown = min(max_drawdown, equity - peak)

    avg_spread = mean(row.spread for row in rows)
    fill_buy = sum(1 for fill in fills if fill.side == "BUY")
    fill_sell = sum(1 for fill in fills if fill.side == "SELL")

    report = "\n".join(
        [
            "market-making backtest",
            "----------------------",
            f"snapshots={len(rows)}",
            f"quoted_snapshots={quoted}",
            f"fills={len(fills)}",
            f"buy_fills={fill_buy}",
            f"sell_fills={fill_sell}",
            f"final_inventory={inventory}",
            f"cash_ticks={cash}",
            f"mark_price={final_mid:.2f}",
            f"final_equity_ticks={final_equity:.2f}",
            f"average_spread_ticks={avg_spread:.2f}",
            f"max_drawdown_ticks={max_drawdown:.2f}",
        ]
    )
    return report, fills


def write_fills(path: str, fills: list[Fill]) -> None:
    output = Path(path)
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["ts", "side", "price", "qty", "inventory_after", "cash_after"])
        for fill in fills:
            writer.writerow([fill.ts, fill.side, fill.price, fill.qty, fill.inventory_after, fill.cash_after])


def main() -> int:
    args = parse_args()
    rows = load_snapshots(args.snapshots)
    report, fills = backtest(rows, args.lot, args.max_inventory, args.min_spread)

    print(report)
    if args.output:
        output = Path(args.output)
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text(report + "\n")
    if args.trades:
        write_fills(args.trades, fills)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
