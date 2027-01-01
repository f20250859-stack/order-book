#pragma once
#include <algorithm>
#include <unordered_map>

#include "types.hpp"

// The faster design. Two changes from MapBook:
//   1. Price levels sit in an array indexed by price, so finding one is O(1).
//   2. Orders sit in one reusable pool and link to each other by index,
//      so resting an order does not allocate a list node.
// The cost: prices must be between 1 and max_price, and after the best level
// empties we walk the array to find the next one.
class ArrayBook {
public:
    explicit ArrayBook(Price max_price = 10000, std::size_t expected_orders = 1024)
        : max_price_(max_price),
          bids_(max_price + 2),
          asks_(max_price + 2),
          best_bid_(0),
          best_ask_(max_price + 1) {
        pool_.reserve(expected_orders);
        index_.reserve(expected_orders);
    }

    bool add(OrderId id, Side side, Price price, Quantity qty, std::vector<Trade>& trades) {
        if (price <= 0 || price > max_price_ || qty <= 0 || index_.count(id)) return false;

        if (side == Side::Buy) {
            while (qty > 0 && best_ask_ <= price) {
                qty = fill_level(asks_[best_ask_], best_ask_, id, qty, trades);
                skip_empty_asks();
            }
        } else {
            while (qty > 0 && best_bid_ >= price) {
                qty = fill_level(bids_[best_bid_], best_bid_, id, qty, trades);
                skip_empty_bids();
            }
        }
        if (qty > 0) rest(id, side, price, qty);
        return true;
    }

    bool cancel(OrderId id) {
        auto it = index_.find(id);
        if (it == index_.end()) return false;
        int slot = it->second;
        Side side = pool_[slot].side;
        Price price = pool_[slot].price;
        index_.erase(it);
        unlink(side == Side::Buy ? bids_[price] : asks_[price], slot);
        if (side == Side::Buy) skip_empty_bids();
        else skip_empty_asks();
        return true;
    }

    Price best_bid() const { return best_bid_ == 0 ? kNoPrice : best_bid_; }
    Price best_ask() const { return best_ask_ > max_price_ ? kNoPrice : best_ask_; }

    Quantity quantity_at(Side side, Price price) const {
        if (price <= 0 || price > max_price_) return 0;
        Quantity sum = 0;
        int slot = (side == Side::Buy ? bids_ : asks_)[price].head;
        for (; slot != kNone; slot = pool_[slot].next) sum += pool_[slot].qty;
        return sum;
    }

    std::size_t size() const { return index_.size(); }

private:
    static constexpr int kNone = -1;

    struct Order {
        OrderId id;
        Quantity qty;
        Price price;
        Side side;
        int prev;
        int next;  // next in the queue, or next free slot once the order is gone
    };
    struct Level {
        int head = kNone;  // oldest order, filled first
        int tail = kNone;  // newest order
    };

    Quantity fill_level(Level& level, Price price, OrderId id, Quantity qty,
                        std::vector<Trade>& trades) {
        while (qty > 0 && level.head != kNone) {
            int slot = level.head;
            Order& first = pool_[slot];
            Quantity filled = std::min(qty, first.qty);
            trades.push_back({first.id, id, price, filled});
            qty -= filled;
            first.qty -= filled;
            if (first.qty == 0) {
                index_.erase(first.id);
                unlink(level, slot);
            }
        }
        return qty;
    }

    void rest(OrderId id, Side side, Price price, Quantity qty) {
        Level& level = side == Side::Buy ? bids_[price] : asks_[price];
        Order order{id, qty, price, side, level.tail, kNone};

        int slot;
        if (free_ != kNone) {
            slot = free_;
            free_ = pool_[slot].next;
            pool_[slot] = order;
        } else {
            slot = static_cast<int>(pool_.size());
            pool_.push_back(order);
        }

        if (level.tail == kNone) level.head = slot;
        else pool_[level.tail].next = slot;
        level.tail = slot;
        index_[id] = slot;

        if (side == Side::Buy) best_bid_ = std::max(best_bid_, price);
        else best_ask_ = std::min(best_ask_, price);
    }

    void unlink(Level& level, int slot) {
        Order& o = pool_[slot];
        if (o.prev == kNone) level.head = o.next;
        else pool_[o.prev].next = o.next;
        if (o.next == kNone) level.tail = o.prev;
        else pool_[o.next].prev = o.prev;
        o.next = free_;  // keep the slot for the next order
        free_ = slot;
    }

    // Stop at 0 and max_price_ + 1, which mean "this side is empty".
    void skip_empty_bids() {
        while (best_bid_ > 0 && bids_[best_bid_].head == kNone) --best_bid_;
    }
    void skip_empty_asks() {
        while (best_ask_ <= max_price_ && asks_[best_ask_].head == kNone) ++best_ask_;
    }

    Price max_price_;
    std::vector<Level> bids_, asks_;
    Price best_bid_, best_ask_;
    std::vector<Order> pool_;
    int free_ = kNone;
    std::unordered_map<OrderId, int> index_;
};
