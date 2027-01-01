#pragma once
#include <algorithm>
#include <functional>
#include <list>
#include <map>
#include <unordered_map>

#include "types.hpp"

// The textbook design: a sorted map of price levels, each holding a queue.
//   add to an existing level / cancel: O(log L), L = number of price levels
//   best price:                        O(1)
class MapBook {
public:
    bool add(OrderId id, Side side, Price price, Quantity qty, std::vector<Trade>& trades) {
        if (price <= 0 || qty <= 0 || index_.count(id)) return false;
        if (side == Side::Buy) {
            qty = match(asks_, id, qty, trades, [price](Price p) { return p <= price; });
            if (qty > 0) rest(bids_, id, side, price, qty);
        } else {
            qty = match(bids_, id, qty, trades, [price](Price p) { return p >= price; });
            if (qty > 0) rest(asks_, id, side, price, qty);
        }
        return true;
    }

    bool cancel(OrderId id) {
        auto it = index_.find(id);
        if (it == index_.end()) return false;
        const Location& where = it->second;
        if (where.side == Side::Buy) erase(bids_, where);
        else erase(asks_, where);
        index_.erase(it);
        return true;
    }

    Price best_bid() const { return bids_.empty() ? kNoPrice : bids_.begin()->first; }
    Price best_ask() const { return asks_.empty() ? kNoPrice : asks_.begin()->first; }

    Quantity quantity_at(Side side, Price price) const {
        return side == Side::Buy ? total(bids_, price) : total(asks_, price);
    }

    std::size_t size() const { return index_.size(); }

private:
    struct Order {
        OrderId id;
        Quantity qty;
    };
    using Queue = std::list<Order>;
    using Bids = std::map<Price, Queue, std::greater<Price>>;  // highest first
    using Asks = std::map<Price, Queue>;                       // lowest first

    // std::list iterators stay valid when other orders are added or removed,
    // which is what lets cancel() jump straight to its order.
    struct Location {
        Side side;
        Price price;
        Queue::iterator order;
    };

    template <class Levels, class Crosses>
    Quantity match(Levels& levels, OrderId id, Quantity qty, std::vector<Trade>& trades,
                   Crosses crosses) {
        while (qty > 0 && !levels.empty() && crosses(levels.begin()->first)) {
            auto level = levels.begin();
            Queue& queue = level->second;
            Order& first = queue.front();
            Quantity filled = std::min(qty, first.qty);
            trades.push_back({first.id, id, level->first, filled});
            qty -= filled;
            first.qty -= filled;
            if (first.qty == 0) {
                index_.erase(first.id);
                queue.pop_front();
                if (queue.empty()) levels.erase(level);
            }
        }
        return qty;
    }

    template <class Levels>
    void rest(Levels& levels, OrderId id, Side side, Price price, Quantity qty) {
        Queue& queue = levels[price];
        queue.push_back({id, qty});
        index_[id] = {side, price, std::prev(queue.end())};
    }

    template <class Levels>
    void erase(Levels& levels, const Location& where) {
        auto level = levels.find(where.price);
        level->second.erase(where.order);
        if (level->second.empty()) levels.erase(level);
    }

    template <class Levels>
    static Quantity total(const Levels& levels, Price price) {
        auto level = levels.find(price);
        Quantity sum = 0;
        if (level != levels.end())
            for (const Order& o : level->second) sum += o.qty;
        return sum;
    }

    Bids bids_;
    Asks asks_;
    std::unordered_map<OrderId, Location> index_;
};
