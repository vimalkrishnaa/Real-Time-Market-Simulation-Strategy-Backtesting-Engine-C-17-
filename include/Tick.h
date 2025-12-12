#ifndef TICK_H
#define TICK_H

#include <string>
#include <chrono>

struct Tick {
    std::string timestamp;
    double price;
    int volume;
    
    Tick() : price(0.0), volume(0) {}
    Tick(const std::string& ts, double p, int v) 
        : timestamp(ts), price(p), volume(v) {}
};

#endif // TICK_H

