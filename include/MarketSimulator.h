#ifndef MARKET_SIMULATOR_H
#define MARKET_SIMULATOR_H

#include "Tick.h"
#include <vector>
#include <memory>

class MarketSimulator {
public:
    MarketSimulator();
    ~MarketSimulator();
    
    // Load market data from CSV file
    bool loadData(const std::string& filename);
    
    // Get tick at specific index
    const Tick& getTick(size_t index) const;
    
    // Get total number of ticks
    size_t getTickCount() const;
    
    // Get current market price
    double getCurrentPrice() const;
    
private:
    std::vector<Tick> ticks_;
    size_t currentIndex_;
    
    // Helper function to parse CSV line
    Tick parseCSVLine(const std::string& line);
};

#endif // MARKET_SIMULATOR_H

