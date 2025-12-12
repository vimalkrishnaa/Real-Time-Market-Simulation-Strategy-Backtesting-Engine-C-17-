#ifndef STRATEGY_H
#define STRATEGY_H

#include "DataLoader.h"
#include <vector>
#include <string>
#include <memory>

// Order structure for trading signals
struct Order {
    enum Side {
        BUY,
        SELL
    };
    
    std::string timestamp;
    double price;
    int qty;
    Side side;
    
    Order() : price(0.0), qty(0), side(BUY) {}
    Order(const std::string& ts, double p, int q, Side s)
        : timestamp(ts), price(p), qty(q), side(s) {}
};

// Abstract base class for trading strategies
class Strategy {
public:
    Strategy() = default;
    virtual ~Strategy() = default;
    
    /**
     * Process a new market tick
     * @param tick Current market tick
     */
    virtual void onTick(const Tick& tick) = 0;
    
    /**
     * Called at the end of an epoch/period (optional hook)
     * Can be used for periodic rebalancing, reporting, etc.
     */
    virtual void onEpochEnd() {}
    
    /**
     * Get all orders generated since last call (or all orders if not cleared)
     * @return Vector of orders/trades that have been generated
     */
    virtual std::vector<Order> getOrders() = 0;
    
    /**
     * Clear stored orders (optional, for resetting strategy state)
     */
    virtual void clearOrders() {}
    
    /**
     * Get strategy name for identification
     */
    virtual std::string getName() const = 0;
};

// Forward declaration
class MovingAverageCrossover;

// Factory function to create MovingAverageCrossover strategy
std::unique_ptr<Strategy> createMovingAverageCrossover(size_t shortWindow = 5, size_t longWindow = 10);

#endif // STRATEGY_H

