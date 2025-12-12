#include "Indicators.h"
#include <cmath>
#include <numeric>
#include <algorithm>

namespace Indicators {

std::vector<double> calcSMA(const std::vector<double>& prices, size_t N) {
    std::vector<double> sma;
    
    if (prices.empty() || N == 0 || N > prices.size()) {
        return sma;
    }
    
    // Reserve space for output vector
    sma.reserve(prices.size());
    
    // First N-1 values are not valid (need at least N values for SMA)
    for (size_t i = 0; i < N - 1; ++i) {
        sma.push_back(0.0);
    }
    
    // Calculate initial SMA (average of first N values)
    double sum = 0.0;
    for (size_t i = 0; i < N; ++i) {
        sum += prices[i];
    }
    sma.push_back(sum / static_cast<double>(N));
    
    // Calculate remaining SMA values using sliding window (single-pass)
    for (size_t i = N; i < prices.size(); ++i) {
        // Remove oldest value, add newest value
        sum = sum - prices[i - N] + prices[i];
        sma.push_back(sum / static_cast<double>(N));
    }
    
    return sma;
}

std::vector<double> calcEMA(const std::vector<double>& prices, size_t N) {
    std::vector<double> ema;
    
    if (prices.empty() || N == 0) {
        return ema;
    }
    
    // Reserve space for output vector
    ema.reserve(prices.size());
    
    // Calculate smoothing factor: alpha = 2 / (N + 1)
    double alpha = 2.0 / static_cast<double>(N + 1);
    
    // First EMA value equals first price
    ema.push_back(prices[0]);
    
    // Calculate EMA for remaining values (single-pass)
    // EMA[i] = alpha * price[i] + (1 - alpha) * EMA[i-1]
    for (size_t i = 1; i < prices.size(); ++i) {
        double emaValue = alpha * prices[i] + (1.0 - alpha) * ema[i - 1];
        ema.push_back(emaValue);
    }
    
    return ema;
}

std::vector<double> calcReturns(const std::vector<double>& prices) {
    std::vector<double> returns;
    
    if (prices.empty()) {
        return returns;
    }
    
    // Reserve space for output vector
    returns.reserve(prices.size());
    
    // First return is 0.0 (no previous price)
    returns.push_back(0.0);
    
    // Calculate returns: return[i] = (price[i] / price[i-1]) - 1
    for (size_t i = 1; i < prices.size(); ++i) {
        if (prices[i - 1] != 0.0) {
            double ret = (prices[i] / prices[i - 1]) - 1.0;
            returns.push_back(ret);
        } else {
            returns.push_back(0.0); // Handle division by zero
        }
    }
    
    return returns;
}

std::vector<double> calcRollingVol(const std::vector<double>& returns, size_t window) {
    std::vector<double> volatility;
    
    if (returns.empty() || window == 0 || window > returns.size()) {
        return volatility;
    }
    
    // Reserve space for output vector
    volatility.reserve(returns.size());
    
    // First window-1 values are not valid (need at least window values)
    for (size_t i = 0; i < window - 1; ++i) {
        volatility.push_back(0.0);
    }
    
    // Calculate rolling standard deviation
    for (size_t i = window - 1; i < returns.size(); ++i) {
        // Calculate mean of current window
        double sum = 0.0;
        for (size_t j = i - window + 1; j <= i; ++j) {
            sum += returns[j];
        }
        double mean = sum / static_cast<double>(window);
        
        // Calculate variance
        double variance = 0.0;
        for (size_t j = i - window + 1; j <= i; ++j) {
            double diff = returns[j] - mean;
            variance += diff * diff;
        }
        variance /= static_cast<double>(window);
        
        // Standard deviation (volatility)
        double vol = std::sqrt(variance);
        volatility.push_back(vol);
    }
    
    return volatility;
}

} // namespace Indicators

