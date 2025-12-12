#include "Backtester.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cmath>
#include <algorithm>
#ifdef __MINGW32__
// MinGW32 GCC 6.3.0 has limited C++11 thread support
// For now, disable multithreading on this platform
#define NO_THREADING
#else
#include <mutex>
#include <thread>
#endif

Backtester::Backtester(MarketReplay& replay, Strategy& strategy)
    : replay_(replay), strategy_(strategy),
      inPosition_(false), entryPrice_(0.0), positionQty_(0),
      cumulativePnL_(0.0), initialCapital_(100000.0) {
}

Results Backtester::run() {
    // Reset state
    inPosition_ = false;
    entryPrice_ = 0.0;
    positionQty_ = 0;
    cumulativePnL_ = 0.0;
    trades_.clear();
    equityCurve_.clear();
    
    // Reset strategy and replay
    strategy_.clearOrders();
    replay_.reset();
    
    std::cout << "Starting backtest..." << std::endl;
    
    // Main simulation loop
    bool hasTick = true;
    double lastPrice = 0.0;
    
    while (hasTick) {
        Tick t = replay_.nextTick(hasTick);
        lastPrice = t.price;
        
        // Process tick through strategy
        strategy_.onTick(t);
        
        // Get and execute any orders generated
        std::vector<Order> orders = strategy_.getOrders();
        for (const Order& order : orders) {
            Trade trade = executeOrder(order, t.price);
            trades_.push_back(trade);
            cumulativePnL_ += trade.realizedPnL;
        }
        
        // Clear processed orders from strategy (so we don't reprocess them)
        strategy_.clearOrders();
        
        // Update equity curve (track unrealized + realized P&L)
        double currentEquity = initialCapital_ + cumulativePnL_;
        if (inPosition_ && positionQty_ > 0) {
            // Add unrealized P&L for long position
            double unrealizedPnL = (t.price - entryPrice_) * positionQty_;
            currentEquity += unrealizedPnL;
        } else if (inPosition_ && positionQty_ < 0) {
            // Add unrealized P&L for short position
            double unrealizedPnL = (entryPrice_ - t.price) * std::abs(positionQty_);
            currentEquity += unrealizedPnL;
        }
        equityCurve_.push_back(std::make_pair(t.timestamp, currentEquity));
    }
    
    // Close any remaining position at last price
    if (inPosition_ && lastPrice > 0.0) {
        Trade closingTrade;
        closingTrade.timestamp = equityCurve_.back().first;
        closingTrade.price = lastPrice;
        
        if (positionQty_ > 0) {
            // Close long position
            closingTrade.side = Order::SELL;
            closingTrade.qty = positionQty_;
            closingTrade.realizedPnL = (lastPrice - entryPrice_) * positionQty_;
        } else {
            // Close short position
            closingTrade.side = Order::BUY;
            closingTrade.qty = std::abs(positionQty_);
            closingTrade.realizedPnL = (entryPrice_ - lastPrice) * std::abs(positionQty_);
        }
        
        trades_.push_back(closingTrade);
        cumulativePnL_ += closingTrade.realizedPnL;
        
        // Update final equity
        double finalEquity = initialCapital_ + cumulativePnL_;
        equityCurve_.push_back(std::make_pair(equityCurve_.back().first, finalEquity));
    }
    
    // Build results
    Results results;
    results.cumulativePnL = cumulativePnL_;
    results.numberOfTrades = static_cast<int>(trades_.size());
    results.trades = trades_;
    results.equityCurve = equityCurve_;
    
    std::cout << "Backtest completed. Total trades: " << results.numberOfTrades 
              << ", Cumulative P&L: $" << std::fixed << std::setprecision(2) 
              << results.cumulativePnL << std::endl;
    
    return results;
}

Trade Backtester::executeOrder(const Order& order, double currentPrice) {
    Trade trade;
    trade.timestamp = order.timestamp;
    trade.price = order.price;
    trade.qty = order.qty;
    trade.side = order.side;
    trade.realizedPnL = 0.0;
    
    if (order.side == Order::BUY) {
        if (inPosition_ && positionQty_ < 0) {
            // Closing short position or covering
            // Calculate realized P&L: (entry price - exit price) * quantity for shorts
            trade.realizedPnL = (entryPrice_ - order.price) * std::abs(positionQty_);
            positionQty_ += order.qty;
            if (positionQty_ == 0) {
                inPosition_ = false;
            } else if (positionQty_ > 0) {
                // Now long
                entryPrice_ = order.price;
            }
        } else if (!inPosition_) {
            // Opening long position
            inPosition_ = true;
            entryPrice_ = order.price;
            positionQty_ = order.qty;
        } else {
            // Adding to long position (simple average entry price)
            double totalValue = (entryPrice_ * positionQty_) + (order.price * order.qty);
            positionQty_ += order.qty;
            entryPrice_ = totalValue / positionQty_;
        }
    } else { // SELL
        if (inPosition_ && positionQty_ > 0) {
            // Closing long position
            // Calculate realized P&L: (exit price - entry price) * quantity
            trade.realizedPnL = (order.price - entryPrice_) * positionQty_;
            positionQty_ -= order.qty;
            if (positionQty_ == 0) {
                inPosition_ = false;
            } else if (positionQty_ < 0) {
                // Now short
                entryPrice_ = order.price;
            }
        } else if (!inPosition_) {
            // Opening short position
            inPosition_ = true;
            entryPrice_ = order.price;
            positionQty_ = -order.qty;  // Negative for short
        } else {
            // Adding to short position
            double totalValue = (entryPrice_ * std::abs(positionQty_)) + (order.price * order.qty);
            positionQty_ -= order.qty;
            entryPrice_ = totalValue / std::abs(positionQty_);
        }
    }
    
    return trade;
}

void Backtester::writeResults(const std::string& filename, const Results& results) {
    std::ofstream outFile(filename);
    if (!outFile.is_open()) {
        std::cerr << "Error: Could not create output file " << filename << std::endl;
        return;
    }
    
    // Write summary statistics
    outFile << "=== Backtest Results ===" << std::endl;
    outFile << "Strategy: (see logs above)" << std::endl;
    outFile << "Cumulative P&L: $" << std::fixed << std::setprecision(2) << results.cumulativePnL << std::endl;
    outFile << "Number of Trades: " << results.numberOfTrades << std::endl;
    
    if (!results.equityCurve.empty()) {
        double initialEquity = results.equityCurve[0].second;
        double finalEquity = results.equityCurve.back().second;
        double totalReturn = ((finalEquity - initialEquity) / initialEquity) * 100.0;
        outFile << "Initial Equity: $" << std::fixed << std::setprecision(2) << initialEquity << std::endl;
        outFile << "Final Equity: $" << std::fixed << std::setprecision(2) << finalEquity << std::endl;
        outFile << "Total Return: " << std::fixed << std::setprecision(2) << totalReturn << "%" << std::endl;
    }
    
    outFile << std::endl;
    
    // Write trades list
    if (!results.trades.empty()) {
        outFile << "=== Trade History ===" << std::endl;
        outFile << "Timestamp,Price,Qty,Side,Realized P&L" << std::endl;
        for (const Trade& trade : results.trades) {
            outFile << trade.timestamp << ","
                    << std::fixed << std::setprecision(2) << trade.price << ","
                    << trade.qty << ","
                    << (trade.side == Order::BUY ? "BUY" : "SELL") << ","
                    << std::fixed << std::setprecision(2) << trade.realizedPnL << std::endl;
        }
        outFile << std::endl;
    }
    
    // Write equity curve CSV
    outFile << "=== Equity Curve ===" << std::endl;
    outFile << "timestamp,equity" << std::endl;
    for (const auto& point : results.equityCurve) {
        outFile << point.first << ","
                << std::fixed << std::setprecision(2) << point.second << std::endl;
    }
    
    outFile.close();
    std::cout << "Results written to: " << filename << std::endl;
}

std::vector<Results> Backtester::runMultiple(
    const std::vector<Tick>& ticks,
    const std::vector<std::function<std::unique_ptr<Strategy>()>>& strategyFactories,
    size_t numThreads) {
    
    if (strategyFactories.empty() || numThreads == 0) {
        return {};
    }
    
#ifdef NO_THREADING
    // Fallback to sequential execution on platforms without thread support
    std::vector<Results> allResults;
    allResults.reserve(strategyFactories.size());
    
    for (size_t i = 0; i < strategyFactories.size(); ++i) {
        auto strategy = strategyFactories[i]();
        MarketReplay replay(ticks);
        Backtester backtester(replay, *strategy);
        allResults.push_back(backtester.run());
    }
    
    return allResults;
#else
    // Limit threads to number of strategies
    size_t actualThreads = std::min(numThreads, strategyFactories.size());
    
    std::vector<Results> allResults(strategyFactories.size());
    std::vector<std::thread> threads;
    std::mutex resultsMutex;
    
    // Function to run a single backtest in a thread
    auto runSingleBacktest = [&](size_t index) {
        // Create strategy from factory
        auto strategy = strategyFactories[index]();
        
        // Create a copy of MarketReplay for this thread
        MarketReplay replay(ticks);
        
        // Create Backtester instance
        Backtester backtester(replay, *strategy);
        
        // Run backtest
        Results result = backtester.run();
        
        // Thread-safe collection of results
        {
            std::lock_guard<std::mutex> lock(resultsMutex);
            allResults[index] = result;
        }
    };
    
    // Launch threads
    for (size_t i = 0; i < actualThreads; ++i) {
        threads.emplace_back(runSingleBacktest, i);
    }
    
    // Wait for all threads to complete
    for (auto& thread : threads) {
        thread.join();
    }
    
    // Run remaining strategies sequentially if there are more than threads
    for (size_t i = actualThreads; i < strategyFactories.size(); ++i) {
        runSingleBacktest(i);
    }
    
    return allResults;
#endif
}

