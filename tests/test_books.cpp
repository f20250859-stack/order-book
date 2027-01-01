#include <cstdio>
#include <cstdlib>
#include <random>

#include "array_book.hpp"
#include "map_book.hpp"
#include "naive_book.hpp"

#define CHECK(x)                                                     \
    do {                                                             \
        if (!(x)) {                                                  \
            std::printf("FAILED %s:%d  %s\n", __FILE__, __LINE__, #x); \
            std::exit(1);                                            \
        }                                                            \
    } while (0)

using Trades = std::vector<Trade>;

template <class Book>
void test_rules() {
    {   // Orders that do not cross just rest.
        Book b;
        Trades t;
        CHECK(b.best_bid() == kNoPrice && b.best_ask() == kNoPrice);
        CHECK(b.add(1, Side::Buy, 100, 10, t));
        CHECK(b.add(2, Side::Sell, 105, 5, t));
        CHECK(t.empty() && b.best_bid() == 100 && b.best_ask() == 105);
    }
    {   // Best price first, and trades happen at the resting price.
        Book b;
        Trades t;
        b.add(1, Side::Sell, 102, 5, t);
        b.add(2, Side::Sell, 101, 5, t);
        b.add(3, Side::Buy, 103, 8, t);
        CHECK((t == Trades{{2, 3, 101, 5}, {1, 3, 102, 3}}));
        CHECK(b.quantity_at(Side::Sell, 102) == 2 && b.best_bid() == kNoPrice);
    }
    {   // Same price: earliest first. What is left of the new order rests.
        Book b;
        Trades t;
        b.add(1, Side::Buy, 100, 4, t);
        b.add(2, Side::Buy, 100, 4, t);
        b.add(3, Side::Sell, 100, 10, t);
        CHECK((t == Trades{{1, 3, 100, 4}, {2, 3, 100, 4}}));
        CHECK(b.best_ask() == 100 && b.quantity_at(Side::Sell, 100) == 2 && b.size() == 1);
    }
    {   // A partly filled order keeps its place in the queue.
        Book b;
        Trades t;
        b.add(1, Side::Buy, 100, 10, t);
        b.add(2, Side::Buy, 100, 10, t);
        b.add(3, Side::Sell, 100, 4, t);
        b.add(4, Side::Sell, 100, 7, t);
        CHECK((t == Trades{{1, 3, 100, 4}, {1, 4, 100, 6}, {2, 4, 100, 1}}));
    }
    {   // Cancel from the middle of a queue, and cancel the best price.
        Book b;
        Trades t;
        for (OrderId id = 1; id <= 3; ++id) b.add(id, Side::Sell, 50, 1, t);
        b.add(4, Side::Sell, 60, 1, t);
        CHECK(b.cancel(2) && !b.cancel(2) && !b.cancel(99));
        b.add(5, Side::Buy, 50, 2, t);
        CHECK((t == Trades{{1, 5, 50, 1}, {3, 5, 50, 1}}));
        CHECK(b.best_ask() == 60 && b.cancel(4) && b.best_ask() == kNoPrice);
    }
    {   // Bad orders are refused and change nothing.
        Book b;
        Trades t;
        CHECK(b.add(1, Side::Buy, 100, 1, t));
        CHECK(!b.add(1, Side::Sell, 100, 1, t));
        CHECK(!b.add(2, Side::Buy, 0, 1, t) && !b.add(2, Side::Buy, 100, 0, t));
        CHECK(t.empty() && b.size() == 1);
    }
}

// Send the same random orders to all three books and compare after every step.
void test_against_naive(unsigned seed, int steps) {
    std::mt19937 rng(seed);
    auto pick = [&](int lo, int hi) { return std::uniform_int_distribution<int>(lo, hi)(rng); };
    NaiveBook naive;
    MapBook map;
    ArrayBook array(40);
    OrderId next_id = 1;

    for (int i = 0; i < steps; ++i) {
        if (next_id > 1 && pick(1, 100) <= 40) {
            // Recent ids are the ones most likely to still be in the book.
            OrderId lo = next_id > 60 ? next_id - 60 : 1;
            OrderId id = pick(static_cast<int>(lo), static_cast<int>(next_id));
            bool expected = naive.cancel(id);
            CHECK(map.cancel(id) == expected && array.cancel(id) == expected);
        } else {
            Side side = pick(0, 1) ? Side::Buy : Side::Sell;
            Price price = pick(1, 40);
            Quantity qty = pick(1, 20);
            Trades a, b, c;
            CHECK(naive.add(next_id, side, price, qty, a));
            CHECK(map.add(next_id, side, price, qty, b));
            CHECK(array.add(next_id, side, price, qty, c));
            CHECK(a == b && a == c);
            ++next_id;
        }
        CHECK(naive.size() == map.size() && naive.size() == array.size());
        CHECK(naive.best_bid() == map.best_bid() && naive.best_bid() == array.best_bid());
        CHECK(naive.best_ask() == map.best_ask() && naive.best_ask() == array.best_ask());
        for (Side s : {Side::Buy, Side::Sell}) {
            Price p = pick(1, 40);
            Quantity q = naive.quantity_at(s, p);
            CHECK(map.quantity_at(s, p) == q && array.quantity_at(s, p) == q);
        }
    }
}

int main() {
    test_rules<NaiveBook>();
    test_rules<MapBook>();
    test_rules<ArrayBook>();
    {
        ArrayBook b(100);
        Trades t;
        CHECK(!b.add(1, Side::Buy, 101, 1, t) && b.add(1, Side::Buy, 100, 1, t));
    }
    for (unsigned seed = 1; seed <= 100; ++seed) test_against_naive(seed, 5000);
    std::printf("All tests passed (500,000 random steps compared across 3 books)\n");
}
