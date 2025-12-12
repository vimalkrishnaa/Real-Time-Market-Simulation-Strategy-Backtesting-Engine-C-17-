#include "Strategy.h"
#include "Indicators.h"
#include <iostream>
#include <deque>
#include <iomanip>

// Moving Average Crossover Strategy
class MovingAverageCrossover : public Strategy {
public:
    MovingAverageCrossover(size_t shortWindow, size_t longWindow)
        : shortWindow_(shortWindow), longWindow_(longWindow),
          inPosition_(false), positionQty_(0),
          lastShortMA_(0.0), lastLongMA_(0.0) {
    }
    
    ~MovingAverageCrossover() = default;
    
    void onTick(const Tick& tick) override {
        // Add price to buffer (use deque for efficient sliding window)
        priceBuffer_.push_back(tick.price);
        
        // Need at least longWindow_ prices to compute both SMAs
        if (priceBuffer_.size() < longWindow_) {
            return;
        }
        
        // Convert deque to vector for SMA calculation
        // We only need the last longWindow_ prices
        std::vector<double> prices(priceBuffer_.end() - longWindow_, priceBuffer_.end());
        
        // Calculate SMAs using Indicators functions
        std::vector<double> smaShort = Indicators::calcSMA(prices, shortWindow_);
        std::vector<double> smaLong = Indicators::calcSMA(prices, longWindow_);
        
        // Get the last valid SMA values (they're at the same index)
        // The last valid short SMA is at index: longWindow_ - 1
        // The last valid long SMA is at index: longWindow_ - 1
        size_t lastIdx = longWindow_ - 1;
        
        // Need at least one previous value to detect crossover
        if (priceBuffer_.size() < longWindow_ + 1) {
            // Store current SMA values for next comparison
            lastShortMA_ = smaShort[lastIdx];
            lastLongMA_ = smaLong[lastIdx];
            return;
        }
        
        double currentShortMA = smaShort[lastIdx];
        double currentLongMA = smaLong[lastIdx];
        
        // Detect crossover
        bool shortAboveLong = currentShortMA > currentLongMA;
        bool prevShortAboveLong = lastShortMA_ > lastLongMA_;
        
        // Buy signal: short crosses above long (golden cross) and not in position
        if (shortAboveLong && !prevShortAboveLong && !inPosition_) {
            // Generate BUY order
            Order buyOrder(tick.timestamp, tick.price, 1, Order::BUY);
            orders_.push_back(buyOrder);
            inPosition_ = true;
            positionQty_ = 1;
            
            std::cout << "[SIGNAL] BUY @ " << tick.timestamp 
                      << " | Price: $" << std::fixed << std::setprecision(2) << tick.price
                      << " | Short MA: $" << std::fixed << std::setprecision(2) << currentShortMA
                      << " | Long MA: $" << std::fixed << std::setprecision(2) << currentLongMA << std::endl;
        }
        // Sell signal: short crosses below long (death cross) and in position
        else if (!shortAboveLong && prevShortAboveLong && inPosition_) {
            // Generate SELL order
            Order sellOrder(tick.timestamp, tick.price, positionQty_, Order::SELL);
            orders_.push_back(sellOrder);
            inPosition_ = false;
            positionQty_ = 0;
            
            std::cout << "[SIGNAL] SELL @ " << tick.timestamp 
                      << " | Price: $" << std::fixed << std::setprecision(2) << tick.price
                      << " | Short MA: $" << std::fixed << std::setprecision(2) << currentShortMA
                      << " | Long MA: $" << std::fixed << std::setprecision(2) << currentLongMA << std::endl;
        }
        
        // Update previous MA values for next comparison
        lastShortMA_ = currentShortMA;
        lastLongMA_ = currentLongMA;
        
        // Keep buffer size manageable - only keep last longWindow_ + 1 prices
        // (need one extra to compare previous values)
        // Using deque, we can efficiently maintain a sliding window
        while (priceBuffer_.size() > longWindow_ + 1) {
            priceBuffer_.pop_front();
        }
    }
    
    void onEpochEnd() override {
        // Optional: can add periodic reporting or rebalancing here
    }
    
    std::vector<Order> getOrders() override {
        return orders_;
    }
    
    void clearOrders() override {
        orders_.clear();
    }
    
    std::string getName() const override {
        return "MovingAverageCrossover(" + std::to_string(shortWindow_) + "/" + std::to_string(longWindow_) + ")";
    }
    
private:
    size_t shortWindow_;
    size_t longWindow_;
    std::deque<double> priceBuffer_;  // Efficient sliding window using deque
    std::vector<Order> orders_;       // Store generated orders
    
    bool inPosition_;
    int positionQty_;
    
    double lastShortMA_;
    double lastLongMA_;
};

// Factory function implementation
std::unique_ptr<Strategy> createMovingAverageCrossover(size_t shortWindow, size_t longWindow) {
    return std::make_unique<MovingAverageCrossover>(shortWindow, longWindow);
}

