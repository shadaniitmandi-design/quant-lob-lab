#!/usr/bin/env python3
"""Generate deterministic order flow for the replay tool."""

from __future__ import annotations

import argparse
import csv
import random
from pathlib import Path


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Generate a synthetic order stream.")
    parser.add_argument("output", help="CSV path to write")
    parser.add_argument("--events", type=int, default=50000, help="number of events to generate")
    parser.add_argument("--seed", type=int, default=7, help="random seed")
    parser.add_argument("--mid", type=int, default=10000, help="starting mid price in ticks")
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    rng = random.Random(args.seed)
    output = Path(args.output)
    output.parent.mkdir(parents=True, exist_ok=True)

    next_id = 1
    live_ids: list[int] = []

    with output.open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["ts", "action", "id", "side", "price", "qty"])

        # Seed both sides of the book without crossing the spread.
        for level in range(40):
            buy_price = args.mid - 10 - level
            sell_price = args.mid + 10 + level
            for side, price in (("B", buy_price), ("S", sell_price)):
                qty = rng.randint(2, 30)
                writer.writerow([next_id, "LIMIT", next_id, side, price, qty])
                live_ids.append(next_id)
                next_id += 1

        for i in range(next_id, args.events + next_id):
            ts = i
            roll = rng.random()
            side = "B" if rng.random() < 0.5 else "S"
            qty = rng.randint(1, 40)

            # The mid walks slowly so the stream does not become a one-way sweep.
            if rng.random() < 0.03:
                args.mid += rng.choice([-1, 1])

            if roll < 0.72:
                offset = rng.randint(-18, 18)
                price = args.mid + offset
                writer.writerow([ts, "LIMIT", next_id, side, price, qty])
                live_ids.append(next_id)
                next_id += 1
            elif roll < 0.88:
                writer.writerow([ts, "MARKET", next_id, side, "", qty])
                next_id += 1
            elif live_ids:
                cancel_id = live_ids[rng.randrange(len(live_ids))]
                writer.writerow([ts, "CANCEL", cancel_id, "", "", ""])

    print(f"wrote {args.events} generated events to {output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
