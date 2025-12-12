#include "MarketReplay.h"
#include <iostream>
#include <sstream>
#include <ctime>
#include <iomanip>
#ifdef _WIN32
#include <windows.h>
#else
#include <thread>
#include <chrono>
#endif

MarketReplay::MarketReplay(const std::vector<Tick>& ticks)
    : ticks_(ticks), currentIndex_(0), realtimeMode_(false) {
}

Tick MarketReplay::nextTick(bool& hasTick) {
    // Check if we've exhausted all ticks
    if (currentIndex_ >= ticks_.size()) {
        hasTick = false;
        return Tick(); // Return empty tick when exhausted
    }
    
    // Get current tick before advancing
    const Tick& currentTick = ticks_[currentIndex_];
    
    // If realtime mode is enabled and not at first tick, add delay based on timestamp difference
    if (realtimeMode_ && currentIndex_ > 0) {
        const Tick& prevTick = ticks_[currentIndex_ - 1];
        long long delayMs = calculateDelayMs(prevTick.timestamp, currentTick.timestamp);
        if (delayMs > 0) {
            #ifdef _WIN32
            Sleep(static_cast<DWORD>(delayMs));
            #else
            std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
            #endif
        }
    }
    
    // Advance index for next call
    currentIndex_++;
    
    // Set hasTick to indicate if there are more ticks available
    hasTick = (currentIndex_ < ticks_.size());
    
    return currentTick;
}

void MarketReplay::reset() {
    currentIndex_ = 0;
}

void MarketReplay::setRealtimeMode(bool enable) {
    realtimeMode_ = enable;
}

bool MarketReplay::hasMore() const {
    return currentIndex_ < ticks_.size();
}

long long MarketReplay::calculateDelayMs(const std::string& prevTimestamp, const std::string& currTimestamp) {
    // Parse ISO 8601 format: YYYY-MM-DDTHH:MM:SS
    // Simple parsing assuming fixed format
    try {
        // Extract time components
        int prevYear, prevMonth, prevDay, prevHour, prevMin, prevSec;
        int currYear, currMonth, currDay, currHour, currMin, currSec;
        
        std::sscanf(prevTimestamp.c_str(), "%d-%d-%dT%d:%d:%d",
                   &prevYear, &prevMonth, &prevDay, &prevHour, &prevMin, &prevSec);
        std::sscanf(currTimestamp.c_str(), "%d-%d-%dT%d:%d:%d",
                   &currYear, &currMonth, &currDay, &currHour, &currMin, &currSec);
        
        // Convert to seconds since epoch (simplified - assumes same year/month for this use case)
        // For simplicity, calculate difference in seconds
        long prevSeconds = prevHour * 3600 + prevMin * 60 + prevSec;
        long currSeconds = currHour * 3600 + currMin * 60 + currSec;
        
        long diffSeconds = currSeconds - prevSeconds;
        
        // If negative, assume it wrapped to next day (or handle differently)
        if (diffSeconds < 0) {
            diffSeconds += 86400; // Add 24 hours
        }
        
        return diffSeconds * 1000; // Convert to milliseconds
    } catch (...) {
        // If parsing fails, return 0 (no delay)
        return 0;
    }
}

