#ifndef BACKTESTER_H
#define BACKTESTER_H

#include "MarketReplay.h"
#include "Strategy.h"
#include <vector>
#include <string>
#include <functional>
#include <memory>
#include <mutex>
#include <thread>

// Trade structure representing executed orders
struct Trade {
    std::string timestamp;
    double price;
    int qty;
    Order::Side side;
    double realizedPnL;  // P&L realized from this trade (0 for opening trades)
    
    Trade() : price(0.0), qty(0), side(Order::BUY), realizedPnL(0.0) {}
    Trade(const std::string& ts, double p, int q, Order::Side s, double pnl = 0.0)
        : timestamp(ts), price(p), qty(q), side(s), realizedPnL(pnl) {}
};

// Results structure containing backtest results
struct Results {
    double cumulativePnL;
    int numberOfTrades;
    std::vector<Trade> trades;
    std::vector<std::pair<std::string, double>> equityCurve;  // (timestamp, equity)
    
    Results() : cumulativePnL(0.0), numberOfTrades(0) {}
};

class Backtester {
public:
    /**
     * Constructor
     * @param replay Reference to MarketReplay instance
     * @param strategy Reference to Strategy instance
     */
    Backtester(MarketReplay& replay, Strategy& strategy);
    
    ~Backtester() = default;
    
    /**
     * Run the backtest simulation
     * @return Results structure containing backtest statistics
     */
    Results run();
    
    /**
     * Write results to file
     * @param filename Output file path
     * @param results Results to write
     */
    static void writeResults(const std::string& filename, const Results& results);
    
    /**
     * Run multiple backtests concurrently using multiple threads
     * @param ticks Vector of ticks to use for replay (each thread gets a copy)
     * @param strategyFactories Vector of strategy factory functions (one per thread)
     * @param numThreads Number of threads to use
     * @return Vector of Results, one for each strategy
     */
    static std::vector<Results> runMultiple(
        const std::vector<Tick>& ticks,
        const std::vector<std::function<std::unique_ptr<Strategy>()>>& strategyFactories,
        size_t numThreads
    );

private:
    MarketReplay& replay_;
    Strategy& strategy_;
    
    // Position tracking
    bool inPosition_;
    double entryPrice_;
    int positionQty_;
    double cumulativePnL_;
    std::vector<Trade> trades_;
    std::vector<std::pair<std::string, double>> equityCurve_;
    double initialCapital_;
    
    /**
     * Execute an order and convert it to a trade
     * @param order Order to execute
     * @param currentPrice Current market price (used for closing trades)
     * @return Trade representing the executed order
     */
    Trade executeOrder(const Order& order, double currentPrice);
};

#endif // BACKTESTER_H

