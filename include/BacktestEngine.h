#ifndef BACKTEST_ENGINE_H
#define BACKTEST_ENGINE_H

#include "MarketSimulator.h"
#include <string>
#include <fstream>

class Strategy;

class BacktestEngine {
public:
    BacktestEngine(MarketSimulator& simulator);
    ~BacktestEngine();
    
    // Run backtest with a strategy
    void runBacktest(Strategy& strategy, const std::string& outputFile);
    
    // Get backtest statistics
    double getTotalReturn() const { return totalReturn_; }
    int getTotalTrades() const { return totalTrades_; }
    
private:
    MarketSimulator& simulator_;
    double totalReturn_;
    int totalTrades_;
    double initialCapital_;
    double currentCapital_;
    double finalValue_;
    
    void writeResults(const std::string& filename, const Strategy& strategy);
};

// Base strategy interface
class Strategy {
public:
    virtual ~Strategy() = default;
    virtual void onTick(const Tick& tick, double& position, double& capital) = 0;
    virtual std::string getName() const = 0;
};

// Simple moving average crossover strategy
class MovingAverageStrategy : public Strategy {
public:
    MovingAverageStrategy(int shortPeriod, int longPeriod);
    void onTick(const Tick& tick, double& position, double& capital) override;
    std::string getName() const override;
    
private:
    int shortPeriod_;
    int longPeriod_;
    std::vector<double> priceHistory_;
    double position_;
};

#endif // BACKTEST_ENGINE_H

