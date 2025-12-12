#ifndef METRICS_H
#define METRICS_H

#include <vector>
#include <string>
#include <utility>

// Forward declaration
struct Results;

// Metrics structure containing performance statistics
struct Metrics {
    double totalReturn;
    double winRate;
    double maxDrawdown;
    double sharpeRatio;
    
    Metrics() : totalReturn(0.0), winRate(0.0), maxDrawdown(0.0), sharpeRatio(0.0) {}
};

namespace MetricsCalculator {

/**
 * Calculate performance metrics from equity curve and trades
 * @param equityCurve Vector of (timestamp, equity) pairs
 * @param realizedPnLPerTrade Vector of realized P&L for each closed trade
 * @param initialCapital Initial capital amount
 * @return Metrics structure with computed statistics
 */
Metrics calculateMetrics(
    const std::vector<std::pair<std::string, double>>& equityCurve,
    const std::vector<double>& realizedPnLPerTrade,
    double initialCapital
);

/**
 * Calculate performance metrics from separate equity and timestamp vectors
 * @param equityValues Vector of equity values over time
 * @param timestamps Vector of timestamps (must match equityValues size)
 * @param realizedPnLPerTrade Vector of realized P&L for each closed trade
 * @param initialCapital Initial capital amount
 * @return Metrics structure with computed statistics
 */
Metrics calculateMetrics(
    const std::vector<double>& equityValues,
    const std::vector<std::string>& timestamps,
    const std::vector<double>& realizedPnLPerTrade,
    double initialCapital
);

/**
 * Calculate performance metrics from Results structure
 * Convenience function that extracts data from Results
 * @param results Results structure from backtest
 * @param initialCapital Initial capital amount
 * @return Metrics structure with computed statistics
 */
Metrics calculateMetricsFromResults(const struct Results& results, double initialCapital);

/**
 * Print metrics summary to console
 * @param metrics Metrics to print
 */
void printMetrics(const Metrics& metrics);

/**
 * Append metrics summary to file
 * @param filename File path to append to
 * @param metrics Metrics to write
 */
void appendMetricsToFile(const std::string& filename, const Metrics& metrics);

} // namespace MetricsCalculator

#endif // METRICS_H

