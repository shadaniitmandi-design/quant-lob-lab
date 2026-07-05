# Notes

These are the notes I kept while building the order book.

## Price priority

The buy side is sorted from high price to low price.

The sell side is sorted from low price to high price.

That means the best bid and best ask are always at the front of the two maps.

## Time priority

At one price, orders are stored in a list.

When two orders have the same price, the older one gets matched first.

## Cancellation

For cancellation, I store the order id in an `unordered_map`.

The map tells me:

- buy side or sell side
- price level
- iterator inside the list

So I do not have to search the whole book when cancelling an order.

## Matching

For a buy order:

- match while best ask is less than or equal to buy price

For a sell order:

- match while best bid is greater than or equal to sell price

The trade happens at the resting order price.

## Prices

I used integer prices.

Example: `10000`, `10001`, `10002`.

This is easier than using `double`, because floating point prices can have small
rounding errors.

## Rough costs

| Operation | Cost |
| --- | --- |
| Add limit order | `O(log P)` |
| Match order | depends on how many orders get filled |
| Cancel order | average `O(1)` lookup |
| Best bid / ask | `O(1)` |

Here `P` is the number of price levels.

## Things I can improve later

- add better tests
- add more edge cases
- try a price ladder instead of `std::map`
- measure latency percentiles
- write cleaner CSV parsing
