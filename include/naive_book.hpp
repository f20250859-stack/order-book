#pragma once
#include "types.hpp"

// Slow on purpose: every operation scans one list of orders.
// It is simple enough to check by eye, so the tests use it as the answer key.
class NaiveBook {
public:
    bool add(OrderId id, Side side, Price price, Quantity qty, std::vector<Trade>& trades) {
        if (price <= 0 || qty <= 0 || find(id) != orders_.size()) return false;

        while (qty > 0) {
            std::size_t best = orders_.size();
            for (std::size_t i = 0; i < orders_.size(); ++i) {
                const Order& o = orders_[i];
                if (o.side == side) continue;
                bool crosses = side == Side::Buy ? o.price <= price : o.price >= price;
                if (!crosses) continue;
                // Strict comparison keeps the earliest order when prices tie.
                if (best == orders_.size() ||
                    (side == Side::Buy ? o.price < orders_[best].price
                                       : o.price > orders_[best].price))
                    best = i;
            }
            if (best == orders_.size()) break;

            Order& o = orders_[best];
            Quantity filled = qty < o.qty ? qty : o.qty;
            trades.push_back({o.id, id, o.price, filled});
            qty -= filled;
            o.qty -= filled;
            if (o.qty == 0) orders_.erase(orders_.begin() + best);
        }
        if (qty > 0) orders_.push_back({id, side, price, qty});
        return true;
    }

    bool cancel(OrderId id) {
        std::size_t i = find(id);
        if (i == orders_.size()) return false;
        orders_.erase(orders_.begin() + i);
        return true;
    }

    Price best_bid() const { return best(Side::Buy); }
    Price best_ask() const { return best(Side::Sell); }

    Quantity quantity_at(Side side, Price price) const {
        Quantity total = 0;
        for (const Order& o : orders_)
            if (o.side == side && o.price == price) total += o.qty;
        return total;
    }

    std::size_t size() const { return orders_.size(); }

private:
    struct Order {
        OrderId id;
        Side side;
        Price price;
        Quantity qty;
    };

    std::size_t find(OrderId id) const {
        std::size_t i = 0;
        while (i < orders_.size() && orders_[i].id != id) ++i;
        return i;
    }

    Price best(Side side) const {
        Price p = kNoPrice;
        for (const Order& o : orders_)
            if (o.side == side &&
                (p == kNoPrice || (side == Side::Buy ? o.price > p : o.price < p)))
                p = o.price;
        return p;
    }

    std::vector<Order> orders_;  // in order of arrival
};
