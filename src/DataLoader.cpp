#include "DataLoader.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <cctype>

bool DataLoader::loadCSV(const std::string& path, std::vector<Tick>& ticks) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Warning: Could not open file: " << path << std::endl;
        return false;
    }
    
    // Reserve capacity based on estimated file size for better performance
    size_t estimatedLines = estimateLineCount(path);
    if (estimatedLines > 0) {
        ticks.reserve(estimatedLines);
    }
    
    std::string line;
    bool firstLine = true;
    size_t lineNumber = 0;
    size_t successCount = 0;
    
    while (std::getline(file, line)) {
        lineNumber++;
        
        // Skip header row
        if (firstLine) {
            firstLine = false;
            continue;
        }
        
        // Skip empty lines after trimming
        std::string trimmedLine = trim(line);
        if (trimmedLine.empty()) {
            continue;
        }
        
        // Parse the line
        Tick tick;
        if (parseLine(trimmedLine, tick)) {
            ticks.push_back(tick);
            successCount++;
        } else {
            std::cerr << "Warning: Parse error on line " << lineNumber 
                      << ", skipping: " << trimmedLine << std::endl;
        }
    }
    
    file.close();
    
    if (ticks.empty()) {
        std::cerr << "Warning: No valid tick data found in file: " << path << std::endl;
        return false;
    }
    
    return true;
}

std::string DataLoader::trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r\f\v");
    if (start == std::string::npos) {
        return "";
    }
    
    size_t end = str.find_last_not_of(" \t\n\r\f\v");
    return str.substr(start, end - start + 1);
}

bool DataLoader::parseLine(const std::string& line, Tick& tick) {
    std::istringstream ss(line);
    std::string token;
    
    // Parse timestamp (first field)
    if (!std::getline(ss, token, ',')) {
        return false;
    }
    tick.timestamp = trim(token);
    if (tick.timestamp.empty()) {
        return false;
    }
    
    // Parse price (second field)
    if (!std::getline(ss, token, ',')) {
        return false;
    }
    token = trim(token);
    if (token.empty()) {
        return false;
    }
    
    try {
        tick.price = std::stod(token);
        if (tick.price < 0.0) {
            return false; // Negative prices are invalid
        }
    } catch (const std::exception& e) {
        return false;
    }
    
    // Parse volume (third field)
    if (!std::getline(ss, token, ',')) {
        return false;
    }
    token = trim(token);
    if (token.empty()) {
        return false;
    }
    
    try {
        tick.volume = std::stol(token);
        if (tick.volume < 0) {
            return false; // Negative volumes are invalid
        }
    } catch (const std::exception& e) {
        return false;
    }
    
    // Ensure no extra fields
    if (std::getline(ss, token, ',')) {
        token = trim(token);
        if (!token.empty()) {
            return false; // Unexpected extra field
        }
    }
    
    return true;
}

size_t DataLoader::estimateLineCount(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        return 0;
    }
    
    std::streampos fileSize = file.tellg();
    file.close();
    
    // Rough estimate: assume average line length of 50 characters
    // This is just for capacity reservation, not critical if inaccurate
    if (fileSize > 0) {
        return static_cast<size_t>(fileSize) / 50;
    }
    
    return 0;
}

