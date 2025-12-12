#include "DataLoader.h"
#include "MarketReplay.h"
#include "Strategy.h"
#include "Backtester.h"
#include "Metrics.h"
#include <iostream>
#include <iomanip>
#include <string>
#include <sstream>
#include <cstdlib>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define mkdir(path, mode) _mkdir(path)
#else
#include <sys/types.h>
#endif

struct Config {
    std::string inputFile = "data/sample_ticks.csv";
    size_t numThreads = 1;
    bool useMultithreading = false;
    size_t shortWindow = 5;
    size_t longWindow = 10;
    std::string outputFile = "results/run_results.txt";
    bool showHelp = false;
};

void printHelp(const char* programName) {
    std::cout << "Usage: " << programName << " [OPTIONS]\n\n";
    std::cout << "Options:\n";
    std::cout << "  -i, --input FILE        Input CSV file path (default: data/sample_ticks.csv)\n";
    std::cout << "  -t, --threads N         Enable multithreading with N threads (default: 1, single-threaded)\n";
    std::cout << "  -s, --short N           Short moving average window (default: 5)\n";
    std::cout << "  -l, --long N            Long moving average window (default: 10)\n";
    std::cout << "  -o, --output FILE       Output results file (default: results/run_results.txt)\n";
    std::cout << "  -h, --help              Show this help message\n\n";
    std::cout << "Examples:\n";
    std::cout << "  " << programName << "                              # Run with defaults\n";
    std::cout << "  " << programName << " -i data/mydata.csv           # Use custom input file\n";
    std::cout << "  " << programName << " --threads 4                  # Run with 4 threads\n";
    std::cout << "  " << programName << " -s 3 -l 8                    # Custom MA windows (3/8)\n";
    std::cout << "  " << programName << " -i data.csv -t 2 -s 7 -l 15  # All options\n";
}

Config parseArguments(int argc, char* argv[]) {
    Config config;
    
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        
        if (arg == "--help" || arg == "-h") {
            config.showHelp = true;
            return config;
        } else if (arg == "--input" || arg == "-i") {
            if (i + 1 < argc) {
                config.inputFile = argv[++i];
            } else {
                std::cerr << "Error: --input requires a file path" << std::endl;
                exit(1);
            }
        } else if (arg == "--threads" || arg == "-t") {
            if (i + 1 < argc) {
                std::istringstream iss(argv[++i]);
                if (!(iss >> config.numThreads) || config.numThreads == 0) {
                    std::cerr << "Error: Invalid thread count" << std::endl;
                    exit(1);
                }
                config.useMultithreading = (config.numThreads > 1);
            } else {
                std::cerr << "Error: --threads requires a number" << std::endl;
                exit(1);
            }
        } else if (arg == "--short" || arg == "-s") {
            if (i + 1 < argc) {
                std::istringstream iss(argv[++i]);
                if (!(iss >> config.shortWindow) || config.shortWindow == 0) {
                    std::cerr << "Error: Invalid short window value" << std::endl;
                    exit(1);
                }
            } else {
                std::cerr << "Error: --short requires a number" << std::endl;
                exit(1);
            }
        } else if (arg == "--long" || arg == "-l") {
            if (i + 1 < argc) {
                std::istringstream iss(argv[++i]);
                if (!(iss >> config.longWindow) || config.longWindow == 0) {
                    std::cerr << "Error: Invalid long window value" << std::endl;
                    exit(1);
                }
            } else {
                std::cerr << "Error: --long requires a number" << std::endl;
                exit(1);
            }
        } else if (arg == "--output" || arg == "-o") {
            if (i + 1 < argc) {
                config.outputFile = argv[++i];
            } else {
                std::cerr << "Error: --output requires a file path" << std::endl;
                exit(1);
            }
        } else {
            std::cerr << "Error: Unknown option " << arg << std::endl;
            std::cerr << "Use --help for usage information" << std::endl;
            exit(1);
        }
    }
    
    // Validate window parameters
    if (config.shortWindow >= config.longWindow) {
        std::cerr << "Error: Short window must be less than long window" << std::endl;
        exit(1);
    }
    
    return config;
}

int main(int argc, char* argv[]) {
    // Show help if no arguments provided
    if (argc == 1) {
        printHelp(argv[0]);
        std::cout << "\nRunning with default settings...\n" << std::endl;
    }
    
    Config config = parseArguments(argc, argv);
    
    if (config.showHelp) {
        printHelp(argv[0]);
        return 0;
    }
    
    // Create results directory if it doesn't exist
    std::string::size_type pos = config.outputFile.find_last_of("/\\");
    if (pos != std::string::npos) {
        std::string dir = config.outputFile.substr(0, pos);
        mkdir(dir.c_str(), 0755);  // Create directory if it doesn't exist
    }
    
    std::cout << "=== Market Backtesting Engine ===" << std::endl;
    std::cout << "Input file: " << config.inputFile << std::endl;
    std::cout << "Strategy: Moving Average Crossover (" << config.shortWindow << "/" << config.longWindow << ")" << std::endl;
    if (config.useMultithreading) {
        std::cout << "Threads: " << config.numThreads << std::endl;
    } else {
        std::cout << "Mode: Single-threaded" << std::endl;
    }
    std::cout << "Output: " << config.outputFile << std::endl;
    std::cout << std::endl;
    
    // Load data using DataLoader
    std::cout << "Loading market data..." << std::endl;
    DataLoader loader;
    std::vector<Tick> ticks;
    
    if (!loader.loadCSV(config.inputFile, ticks)) {
        std::cerr << "Error: Failed to load data from " << config.inputFile << std::endl;
        return 1;
    }
    
    std::cout << "Loaded " << ticks.size() << " ticks" << std::endl;
    
    if (ticks.empty()) {
        std::cerr << "Error: No tick data loaded" << std::endl;
        return 1;
    }
    
    // Initialize MarketReplay
    MarketReplay replay(ticks);
    
    // Initialize Strategy and Backtester
    if (config.useMultithreading && config.numThreads > 1) {
        // Multi-threaded mode: create multiple strategy instances with different params
        std::cout << "\nRunning multi-threaded backtest..." << std::endl;
        
        std::vector<std::function<std::unique_ptr<Strategy>()>> strategyFactories;
        
        // Create strategies with different parameters
        strategyFactories.push_back([config]() { 
            return createMovingAverageCrossover(config.shortWindow, config.longWindow); 
        });
        strategyFactories.push_back([config]() { 
            return createMovingAverageCrossover(config.shortWindow - 1, config.longWindow - 1); 
        });
        strategyFactories.push_back([config]() { 
            return createMovingAverageCrossover(config.shortWindow + 1, config.longWindow + 1); 
        });
        
        // Limit to available strategies
        size_t actualStrategies = std::min(strategyFactories.size(), config.numThreads);
        strategyFactories.resize(actualStrategies);
        
        // Run multiple backtests concurrently
        auto results = Backtester::runMultiple(ticks, strategyFactories, config.numThreads);
        
        // Process results
        for (size_t i = 0; i < results.size(); ++i) {
            std::string strategyOutputFile = config.outputFile;
            if (results.size() > 1) {
                // Add index to filename if multiple strategies
                std::string::size_type lastDot = config.outputFile.find_last_of(".");
                std::string::size_type lastSlash = config.outputFile.find_last_of("/\\");
                if (lastDot != std::string::npos && (lastSlash == std::string::npos || lastDot > lastSlash)) {
                    std::string path = config.outputFile.substr(0, lastSlash + 1);
                    std::string stem = config.outputFile.substr(lastSlash + 1, lastDot - lastSlash - 1);
                    std::string ext = config.outputFile.substr(lastDot);
                    strategyOutputFile = path + stem + "_" + std::to_string(i) + ext;
                } else {
                    strategyOutputFile = config.outputFile + "_" + std::to_string(i);
                }
            }
            
            Backtester::writeResults(strategyOutputFile, results[i]);
            
            // Calculate and append metrics
            Metrics metrics = MetricsCalculator::calculateMetricsFromResults(results[i], 100000.0);
            MetricsCalculator::appendMetricsToFile(strategyOutputFile, metrics);
            
            // Print summary
            std::cout << "\nStrategy " << (i + 1) << " Results:" << std::endl;
            MetricsCalculator::printMetrics(metrics);
        }
    } else {
        // Single-threaded mode
        std::cout << "\nRunning backtest..." << std::endl;
        
        auto strategy = createMovingAverageCrossover(config.shortWindow, config.longWindow);
        Backtester backtester(replay, *strategy);
        
        Results results = backtester.run();
        
        // Write results
        Backtester::writeResults(config.outputFile, results);
        
        // Calculate metrics
        Metrics metrics = MetricsCalculator::calculateMetricsFromResults(results, 100000.0);
        MetricsCalculator::appendMetricsToFile(config.outputFile, metrics);
        
        // Print summary
        std::cout << "\n=== Run Summary ===" << std::endl;
        std::cout << "Total Trades: " << results.numberOfTrades << std::endl;
        std::cout << "Cumulative P&L: $" << std::fixed << std::setprecision(2) << results.cumulativePnL << std::endl;
        MetricsCalculator::printMetrics(metrics);
        std::cout << "Results saved to: " << config.outputFile << std::endl;
    }
    
    return 0;
}
