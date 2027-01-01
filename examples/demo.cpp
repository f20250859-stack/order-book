#include <cstdio>

#include "array_book.hpp"

int main() {
    ArrayBook book;
    std::vector<Trade> trades;
    book.add(1, Side::Buy, 100, 10, trades);
    book.add(2, Side::Buy, 99, 5, trades);
    book.add(3, Side::Sell, 103, 8, trades);
    std::printf("best bid %d, best ask %d\n", book.best_bid(), book.best_ask());

    book.add(4, Side::Sell, 99, 12, trades);  // sells into both buyers
    for (const Trade& t : trades)
        std::printf("order %llu sold %lld to order %llu at %d\n",
                    (unsigned long long)t.incoming, (long long)t.quantity,
                    (unsigned long long)t.resting, t.price);
    std::printf("best bid %d, best ask %d\n", book.best_bid(), book.best_ask());
}
