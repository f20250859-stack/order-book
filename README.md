# Limit order book in C++

A limit order book is the list of buy and sell offers an exchange keeps. When a
new order's price meets one already waiting, a trade happens. This project builds
that matching engine twice, a standard version and a faster one, and checks both
against a slow version that is easy to verify by eye.

## Rules

- **Best price first, then earliest order.**
- Trades happen at the price of the order that was already waiting.
- Whatever is left of a new order waits in the book.
- Any waiting order can be cancelled by its id.

## Three versions, one interface

| Class | How it stores orders | Finding a price level |
| --- | --- | --- |
| `NaiveBook` | one list, scanned every time | scans every order |
| `MapBook` | sorted map of prices, each with a linked-list queue | O(log L) for L levels |
| `ArrayBook` | array indexed by price, orders in a reusable pool | O(1) |

`ArrayBook` avoids tree lookups and a list allocation per order. In return, prices must
fall between 1 and a fixed maximum, and it has to walk along the array to find
the next best price when a level empties.

## Results

2,000,000 events (about 45% cancels) around a drifting price, median of 7 runs,
on an Arm Cortex-A78 with GCC 13.3:

| | Million events per second |
| --- | --- |
| `MapBook` | 7.4 |
| `ArrayBook` | 13.1 (1.8x) |

Speeds depend on the machine, so run `bench` to get your own.

## Testing

- Hand-written cases for each rule.
- 500,000 random adds and cancels sent to all three books. After every step, the
  trades, best prices, sizes and a sampled level must match.

## Build and run

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release
```

Then run `demo` or `bench` from the `build` folder (`build/Release` with Visual Studio).

## Limits

- One instrument, one thread, limit orders only.
- Both fast books still use a hash map to find an order by id, a likely next
  thing to improve.
- The benchmark uses generated orders, not real market data.
