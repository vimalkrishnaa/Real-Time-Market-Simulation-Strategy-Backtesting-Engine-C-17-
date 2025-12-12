#include "Metrics.h"
#include "Backtester.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <numeric>
#include <vector>

namespace MetricsCalculator {

Metrics calculateMetrics(
    const std::vector<std::pair<std::string, double>>& equityCurve,
    const std::vector<double>& realizedPnLPerTrade,
    double initialCapital) {
    
    Metrics metrics;
    
    if (equityCurve.empty() || initialCapital <= 0.0) {
        return metrics;
    }
    
    // 1. Calculate total return (cumulative P&L)
    double finalEquity = equityCurve.back().second;
    metrics.totalReturn = finalEquity - initialCapital;
    
    // 2. Calculate win rate (percentage of profitable trades)
    if (!realizedPnLPerTrade.empty()) {
        int winningTrades = 0;
        int totalClosedTrades = 0;
        
        for (double pnl : realizedPnLPerTrade) {
            if (pnl != 0.0) {  // Only count closed trades (non-zero P&L)
                totalClosedTrades++;
                if (pnl > 0.0) {
                    winningTrades++;
                }
            }
        }
        
        if (totalClosedTrades > 0) {
            metrics.winRate = (static_cast<double>(winningTrades) / totalClosedTrades) * 100.0;
        }
    }
    
    // 3. Calculate max drawdown from equity curve
    if (equityCurve.size() > 1) {
        double peak = equityCurve[0].second;
        double maxDD = 0.0;
        
        for (const auto& point : equityCurve) {
            double equity = point.second;
            if (equity > peak) {
                peak = equity;
            }
            double drawdown = (peak - equity) / peak * 100.0;  // Percentage drawdown
            if (drawdown > maxDD) {
                maxDD = drawdown;
            }
        }
        metrics.maxDrawdown = maxDD;
    }
    
    // 4. Calculate Sharpe ratio from equity curve returns
    if (equityCurve.size() > 1) {
        std::vector<double> returns;
        returns.reserve(equityCurve.size() - 1);
        
        // Calculate daily returns: (equity[i] / equity[i-1]) - 1
        for (size_t i = 1; i < equityCurve.size(); ++i) {
            double prevEquity = equityCurve[i - 1].second;
            if (prevEquity > 0.0) {
                double ret = (equityCurve[i].second / prevEquity) - 1.0;
                returns.push_back(ret);
            }
        }
        
        if (returns.size() > 1) {
            // Calculate mean and standard deviation
            double sum = std::accumulate(returns.begin(), returns.end(), 0.0);
            double mean = sum / returns.size();
            
            double variance = 0.0;
            for (double ret : returns) {
                variance += (ret - mean) * (ret - mean);
            }
            variance /= returns.size();
            double stdDev = std::sqrt(variance);
            
            // Annualize Sharpe ratio
            // If sample is small, use simple mean/std and annualize with 252 trading days
            if (stdDev > 0.0) {
                // Annualized return = mean * 252
                // Annualized volatility = stdDev * sqrt(252)
                double annualizedReturn = mean * 252.0;
                double annualizedVol = stdDev * std::sqrt(252.0);
                
                // Sharpe ratio = (return - riskFreeRate) / volatility
                // Assuming risk-free rate = 0 for simplicity
                metrics.sharpeRatio = annualizedReturn / annualizedVol;
            }
        }
    }
    
    return metrics;
}

Metrics calculateMetrics(
    const std::vector<double>& equityValues,
    const std::vector<std::string>& timestamps,
    const std::vector<double>& realizedPnLPerTrade,
    double initialCapital) {
    
    // Convert to paired format
    if (equityValues.size() != timestamps.size()) {
        return Metrics();  // Invalid input
    }
    
    std::vector<std::pair<std::string, double>> equityCurve;
    equityCurve.reserve(equityValues.size());
    
    for (size_t i = 0; i < equityValues.size(); ++i) {
        equityCurve.push_back(std::make_pair(timestamps[i], equityValues[i]));
    }
    
    return calculateMetrics(equityCurve, realizedPnLPerTrade, initialCapital);
}

void printMetrics(const Metrics& metrics) {
    std::cout << "\n=== Performance Metrics ===" << std::endl;
    std::cout << "Total Return (P&L): $" << std::fixed << std::setprecision(2) << metrics.totalReturn << std::endl;
    std::cout << "Win Rate: " << std::fixed << std::setprecision(2) << metrics.winRate << "%" << std::endl;
    std::cout << "Max Drawdown: " << std::fixed << std::setprecision(2) << metrics.maxDrawdown << "%" << std::endl;
    std::cout << "Sharpe Ratio: " << std::fixed << std::setprecision(4) << metrics.sharpeRatio << std::endl;
    std::cout << "===========================\n" << std::endl;
}

void appendMetricsToFile(const std::string& filename, const Metrics& metrics) {
    std::ofstream outFile(filename, std::ios::app);  // Append mode
    if (!outFile.is_open()) {
        std::cerr << "Error: Could not open file for appending: " << filename << std::endl;
        return;
    }
    
    outFile << "\n=== Performance Metrics ===" << std::endl;
    outFile << "Total Return (P&L): $" << std::fixed << std::setprecision(2) << metrics.totalReturn << std::endl;
    outFile << "Win Rate: " << std::fixed << std::setprecision(2) << metrics.winRate << "%" << std::endl;
    outFile << "Max Drawdown: " << std::fixed << std::setprecision(2) << metrics.maxDrawdown << "%" << std::endl;
    outFile << "Sharpe Ratio: " << std::fixed << std::setprecision(4) << metrics.sharpeRatio << std::endl;
    outFile << "===========================" << std::endl;
    
    outFile.close();
}

Metrics calculateMetricsFromResults(const struct Results& results, double initialCapital) {
    // Extract realized P&L from trades
    std::vector<double> realizedPnLPerTrade;
    realizedPnLPerTrade.reserve(results.trades.size());
    
    for (const Trade& trade : results.trades) {
        if (trade.realizedPnL != 0.0) {  // Only include closed trades
            realizedPnLPerTrade.push_back(trade.realizedPnL);
        }
    }
    
    return calculateMetrics(results.equityCurve, realizedPnLPerTrade, initialCapital);
}

} // namespace MetricsCalculator

