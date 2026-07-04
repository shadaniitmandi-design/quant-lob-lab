# Latency and Data Structure Notes

This project is deliberately small enough to read in one sitting, but the data
structures are the same ones I would reach for in a first version of a matching
engine.

## Price-Time Priority

The book keeps two sorted maps:

- bids: `std::map<Price, Level, std::greater<Price>>`
- asks: `std::map<Price, Level, std::less<Price>>`

This makes the best bid and best ask available at `begin()`. Each price level
stores a `std::list<Order>`, so resting orders are matched FIFO inside a level.
That gives normal price-time priority:

1. better price wins first
2. for equal price, older order wins first

## Cancellation

Each live order id is stored in an `unordered_map<OrderId, Location>`. The
location contains side, price, and a list iterator. That means cancellation does
not scan the whole book:

- id lookup: average `O(1)`
- erase from price level: `O(1)`
- erase empty price level from the map: `O(log P)`

The important trade-off is memory. Keeping an index costs extra memory per live
order, but it keeps cancellation realistic. A book that scans for cancellation
looks fine in toy demos and then collapses when cancel traffic gets heavy.

## Matching

For a limit buy, the engine keeps consuming the lowest ask while `ask <= limit`.
For a limit sell, it consumes the highest bid while `bid >= limit`.

The trade price is always the resting order's price. This is the usual rule in
continuous limit order books: the incoming order pays the price already shown in
the book.

## Price Representation

Prices are signed integers in ticks. The code never uses floating point for book
prices. That avoids rounding bugs such as `100.10 + 0.20` not being exactly
representable in binary floating point.

The replay and benchmark examples use numbers like `10000`, which you can read
as paise, cents, or basis ticks depending on the instrument.

## Complexity Summary

Let `P` be the number of live price levels and `K` be the number of resting
orders touched by an incoming order.

| Operation | Expected cost |
| --- | --- |
| Add non-crossing limit order | `O(log P)` |
| Market or crossing limit order | `O(K log P)` worst case across emptied levels |
| Cancel by id | average `O(1)` plus `O(log P)` if the level is erased |
| Best bid / ask | `O(1)` |

## Benchmark Caveats

The benchmark is useful for comparing local changes, not for claiming exchange
grade performance. It runs a deterministic mix of limits, markets, and cancels
on one thread. It does not include networking, binary decoding, risk checks,
logging durability, or CPU pinning.

Things I would try next:

- switch from `std::map` to a price ladder when the instrument has a tight known
  tick range
- use a custom allocator for orders and price levels
- write a binary event format and avoid CSV parsing in hot paths
- add property tests that compare the engine against a slower reference model
- collect latency percentiles instead of only throughput
