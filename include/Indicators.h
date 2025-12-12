#ifndef INDICATORS_H
#define INDICATORS_H

#include <vector>
#include <cstddef>

namespace Indicators {

/**
 * Calculate Simple Moving Average (SMA) for a given window size N
 * @param prices Vector of price values
 * @param N Window size for moving average
 * @return Vector of SMA values (first N-1 values are 0.0, then SMA values)
 */
std::vector<double> calcSMA(const std::vector<double>& prices, size_t N);

/**
 * Calculate Exponential Moving Average (EMA) for a given window size N
 * @param prices Vector of price values
 * @param N Window size (used to calculate smoothing factor alpha = 2/(N+1))
 * @return Vector of EMA values (first value equals first price, then EMA values)
 */
std::vector<double> calcEMA(const std::vector<double>& prices, size_t N);

/**
 * Calculate daily returns from price series
 * @param prices Vector of price values
 * @return Vector of returns (first value is 0.0, then (price[i]/price[i-1] - 1))
 */
std::vector<double> calcReturns(const std::vector<double>& prices);

/**
 * Calculate rolling volatility (standard deviation of returns) over a window
 * @param returns Vector of return values
 * @param window Window size for rolling standard deviation
 * @return Vector of volatility values (first window-1 values are 0.0, then volatility values)
 */
std::vector<double> calcRollingVol(const std::vector<double>& returns, size_t window);

} // namespace Indicators

#endif // INDICATORS_H

