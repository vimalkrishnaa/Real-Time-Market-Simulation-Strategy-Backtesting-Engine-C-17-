#ifndef DATA_LOADER_H
#define DATA_LOADER_H

#include <string>
#include <vector>

// Tick data structure
struct Tick {
    std::string timestamp;
    double price;
    long volume;
    
    Tick() : price(0.0), volume(0L) {}
    Tick(const std::string& ts, double p, long v) 
        : timestamp(ts), price(p), volume(v) {}
};

class DataLoader {
public:
    DataLoader() = default;
    ~DataLoader() = default;
    
    /**
     * Load CSV file and populate ticks vector
     * @param path Path to the CSV file
     * @param ticks Vector to populate with tick data
     * @return true if file was loaded successfully, false otherwise
     */
    bool loadCSV(const std::string& path, std::vector<Tick>& ticks);
    
private:
    /**
     * Trim whitespace from both ends of a string
     */
    std::string trim(const std::string& str);
    
    /**
     * Parse a single CSV line into a Tick object
     * @param line CSV line to parse
     * @param tick Reference to Tick object to populate
     * @return true if parsing succeeded, false otherwise
     */
    bool parseLine(const std::string& line, Tick& tick);
    
    /**
     * Estimate number of lines in file for vector capacity reservation
     */
    size_t estimateLineCount(const std::string& path);
};

#endif // DATA_LOADER_H

