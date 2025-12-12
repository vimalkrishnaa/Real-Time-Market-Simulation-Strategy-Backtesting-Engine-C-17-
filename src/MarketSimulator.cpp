#include "MarketSimulator.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

MarketSimulator::MarketSimulator() : currentIndex_(0) {
}

MarketSimulator::~MarketSimulator() {
}

bool MarketSimulator::loadData(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << filename << std::endl;
        return false;
    }
    
    std::string line;
    bool firstLine = true;
    
    while (std::getline(file, line)) {
        // Skip header line
        if (firstLine) {
            firstLine = false;
            continue;
        }
        
        // Skip empty lines
        if (line.empty()) {
            continue;
        }
        
        Tick tick = parseCSVLine(line);
        ticks_.push_back(tick);
    }
    
    file.close();
    return !ticks_.empty();
}

Tick MarketSimulator::parseCSVLine(const std::string& line) {
    Tick tick;
    std::istringstream ss(line);
    std::string token;
    
    // Parse timestamp
    if (std::getline(ss, token, ',')) {
        tick.timestamp = token;
    }
    
    // Parse price
    if (std::getline(ss, token, ',')) {
        tick.price = std::stod(token);
    }
    
    // Parse volume
    if (std::getline(ss, token, ',')) {
        tick.volume = std::stoi(token);
    }
    
    return tick;
}

const Tick& MarketSimulator::getTick(size_t index) const {
    return ticks_[index];
}

size_t MarketSimulator::getTickCount() const {
    return ticks_.size();
}

double MarketSimulator::getCurrentPrice() const {
    if (ticks_.empty() || currentIndex_ >= ticks_.size()) {
        return 0.0;
    }
    return ticks_[currentIndex_].price;
}

