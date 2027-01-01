#include <algorithm>
#include <chrono>
#include <cstdio>
#include <random>

#include "array_book.hpp"
#include "map_book.hpp"

struct Event {
    bool is_cancel;
    OrderId id;
    Side side;
    Price price;
    Quantity qty;
};

// Orders cluster around a price that drifts, as in a real market.
// About 45% of events are cancels.
std::vector<Event> make_events(std::size_t n) {
    std::mt19937 rng(7);
    std::normal_distribution<double> offset(0, 20), drift(0, 0.05);
    std::vector<Event> events;
    events.reserve(n);
    std::vector<OrderId> live;
    OrderId next_id = 1;
    double mid = 5000;
    while (events.size() < n) {
        mid = std::clamp(mid + drift(rng), 1000.0, 9000.0);
        if (!live.empty() && rng() % 100 < 45) {
            std::size_t i = rng() % live.size();
            events.push_back({true, live[i], Side::Buy, 0, 0});
            live[i] = live.back();
            live.pop_back();
        } else {
            Side side = rng() % 2 ? Side::Buy : Side::Sell;
            double price = mid + offset(rng) + (side == Side::Buy ? -15 : 15);
            events.push_back({false, next_id, side, static_cast<Price>(price),
                              static_cast<Quantity>(1 + rng() % 100)});
            live.push_back(next_id++);
        }
    }
    return events;
}

template <class Book>
double million_per_second(const std::vector<Event>& events, std::size_t& trade_count) {
    std::vector<double> speeds;
    for (int run = 0; run < 7; ++run) {
        Book book;
        std::vector<Trade> trades;
        trades.reserve(64);
        trade_count = 0;
        auto start = std::chrono::steady_clock::now();
        for (const Event& e : events) {
            if (e.is_cancel) {
                book.cancel(e.id);
            } else {
                trades.clear();
                book.add(e.id, e.side, e.price, e.qty, trades);
                trade_count += trades.size();
            }
        }
        std::chrono::duration<double> t = std::chrono::steady_clock::now() - start;
        speeds.push_back(events.size() / t.count() / 1e6);
    }
    std::sort(speeds.begin(), speeds.end());
    return speeds[speeds.size() / 2];  // median of 7 runs
}

int main() {
    auto events = make_events(2'000'000);
    std::size_t map_trades = 0, array_trades = 0;
    double map = million_per_second<MapBook>(events, map_trades);
    double array = million_per_second<ArrayBook>(events, array_trades);
    std::printf("2,000,000 events, %zu trades, median of 7 runs\n", map_trades);
    std::printf("MapBook    %6.2f million events/s\n", map);
    std::printf("ArrayBook  %6.2f million events/s  (%.2fx)\n", array, array / map);
    return map_trades == array_trades ? 0 : 1;
}
