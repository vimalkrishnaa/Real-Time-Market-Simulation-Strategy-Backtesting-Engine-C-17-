#ifndef MARKET_REPLAY_H
#define MARKET_REPLAY_H

#include "DataLoader.h"
#include <vector>
#include <chrono>
#include <thread>

class MarketReplay {
public:
    /**
     * Constructor
     * @param ticks Vector of ticks to replay (stored by reference for efficiency)
     */
    explicit MarketReplay(const std::vector<Tick>& ticks);
    
    ~MarketReplay() = default;
    
    /**
     * Get the next tick in the replay
     * @param hasTick Output parameter: set to true if tick is available, false if exhausted
     * @return The current tick (before advancing)
     */
    Tick nextTick(bool& hasTick);
    
    /**
     * Reset the replay to the beginning
     */
    void reset();
    
    /**
     * Enable/disable realtime simulation with delays between ticks
     * @param enable If true, adds delays based on timestamp differences
     */
    void setRealtimeMode(bool enable);
    
    /**
     * Check if there are more ticks available
     * @return true if more ticks available, false otherwise
     */
    bool hasMore() const;
    
    /**
     * Get current index position
     * @return Current index (0-based)
     */
    size_t getCurrentIndex() const { return currentIndex_; }
    
    /**
     * Get total number of ticks
     * @return Total tick count
     */
    size_t getTickCount() const { return ticks_.size(); }

private:
    const std::vector<Tick>& ticks_;
    size_t currentIndex_;
    bool realtimeMode_;
    
    /**
     * Calculate delay in milliseconds between two timestamps
     * Assumes ISO 8601 format: YYYY-MM-DDTHH:MM:SS
     */
    long long calculateDelayMs(const std::string& prevTimestamp, const std::string& currTimestamp);
};

#endif // MARKET_REPLAY_H

