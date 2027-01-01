#pragma once
#include <cstdint>
#include <vector>

// Prices are whole ticks (for example, paise or cents), never floating point.
using OrderId = std::uint64_t;
using Price = std::int32_t;
using Quantity = std::int64_t;

enum class Side { Buy, Sell };

struct Trade {
    OrderId resting;   // order that was already in the book
    OrderId incoming;  // order that caused the trade
    Price price;       // always the resting order's price
    Quantity quantity;

    bool operator==(const Trade& o) const {
        return resting == o.resting && incoming == o.incoming &&
               price == o.price && quantity == o.quantity;
    }
};

// Returned by best_bid() and best_ask() when that side is empty.
constexpr Price kNoPrice = -1;
