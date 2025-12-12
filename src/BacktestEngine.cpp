#include "BacktestEngine.h"
#include <iostream>
#include <cmath>

BacktestEngine::BacktestEngine(MarketSimulator& simulator) 
    : simulator_(simulator), totalReturn_(0.0), totalTrades_(0), 
      initialCapital_(100000.0), currentCapital_(100000.0), finalValue_(0.0) {
}

BacktestEngine::~BacktestEngine() {
}

void BacktestEngine::runBacktest(Strategy& strategy, const std::string& outputFile) {
    totalReturn_ = 0.0;
    totalTrades_ = 0;
    currentCapital_ = initialCapital_;
    double position = 0.0; // Number of shares
    
    std::cout << "Starting backtest with strategy: " << strategy.getName() << std::endl;
    std::cout << "Initial capital: $" << initialCapital_ << std::endl;
    
    size_t tickCount = simulator_.getTickCount();
    double lastPrice = 0.0;
    
    for (size_t i = 0; i < tickCount; ++i) {
        const Tick& tick = simulator_.getTick(i);
        
        // Execute strategy logic
        strategy.onTick(tick, position, currentCapital_);
        
        // Track trades (simplified: count position changes)
        if (i > 0 && std::abs(position) > 0.001) {
            if (lastPrice > 0.0 && std::abs(tick.price - lastPrice) > 0.01) {
                totalTrades_++;
            }
        }
        
        lastPrice = tick.price;
    }
    
    // Calculate final return
    finalValue_ = currentCapital_ + (position * lastPrice);
    totalReturn_ = ((finalValue_ - initialCapital_) / initialCapital_) * 100.0;
    
    std::cout << "Backtest completed." << std::endl;
    std::cout << "Final capital: $" << finalValue_ << std::endl;
    std::cout << "Total return: " << totalReturn_ << "%" << std::endl;
    std::cout << "Total trades: " << totalTrades_ << std::endl;
    
    writeResults(outputFile, strategy);
}

void BacktestEngine::writeResults(const std::string& filename, const Strategy& strategy) {
    std::ofstream outFile(filename);
    if (!outFile.is_open()) {
        std::cerr << "Error: Could not create output file " << filename << std::endl;
        return;
    }
    
    outFile << "=== Backtest Results ===" << std::endl;
    outFile << "Strategy: " << strategy.getName() << std::endl;
    outFile << "Initial Capital: $" << initialCapital_ << std::endl;
    outFile << "Final Capital: $" << finalValue_ << std::endl;
    outFile << "Total Return: " << totalReturn_ << "%" << std::endl;
    outFile << "Total Trades: " << totalTrades_ << std::endl;
    outFile << "Ticks Processed: " << simulator_.getTickCount() << std::endl;
    
    outFile.close();
    std::cout << "Results written to: " << filename << std::endl;
}

// MovingAverageStrategy Implementation
MovingAverageStrategy::MovingAverageStrategy(int shortPeriod, int longPeriod)
    : shortPeriod_(shortPeriod), longPeriod_(longPeriod), position_(0.0) {
}

void MovingAverageStrategy::onTick(const Tick& tick, double& position, double& capital) {
    priceHistory_.push_back(tick.price);
    
    // Need enough data points for long period
    if (priceHistory_.size() < static_cast<size_t>(longPeriod_)) {
        return;
    }
    
    // Calculate short MA
    double shortMA = 0.0;
    for (size_t i = priceHistory_.size() - shortPeriod_; i < priceHistory_.size(); ++i) {
        shortMA += priceHistory_[i];
    }
    shortMA /= shortPeriod_;
    
    // Calculate long MA
    double longMA = 0.0;
    for (size_t i = priceHistory_.size() - longPeriod_; i < priceHistory_.size(); ++i) {
        longMA += priceHistory_[i];
    }
    longMA /= longPeriod_;
    
    // Trading logic: buy when short MA crosses above long MA
    if (priceHistory_.size() > static_cast<size_t>(longPeriod_)) {
        double prevShortMA = 0.0;
        double prevLongMA = 0.0;
        
        for (size_t i = priceHistory_.size() - shortPeriod_ - 1; i < priceHistory_.size() - 1; ++i) {
            prevShortMA += priceHistory_[i];
        }
        prevShortMA /= shortPeriod_;
        
        for (size_t i = priceHistory_.size() - longPeriod_ - 1; i < priceHistory_.size() - 1; ++i) {
            prevLongMA += priceHistory_[i];
        }
        prevLongMA /= longPeriod_;
        
        // Buy signal: short MA crosses above long MA
        if (prevShortMA <= prevLongMA && shortMA > longMA && position <= 0.0) {
            position = capital / tick.price * 0.95; // Use 95% of capital
            capital = 0.0;
        }
        // Sell signal: short MA crosses below long MA
        else if (prevShortMA >= prevLongMA && shortMA < longMA && position > 0.0) {
            capital = position * tick.price * 0.95; // 5% transaction cost
            position = 0.0;
        }
    }
}

std::string MovingAverageStrategy::getName() const {
    return "Moving Average Crossover (" + std::to_string(shortPeriod_) + "/" + 
           std::to_string(longPeriod_) + ")";
}

