# Real-Time Market Simulation & Strategy Backtesting Engine

A comprehensive C++17 implementation of a real-time market simulation and strategy backtesting engine. This project provides a complete framework for loading historical market data, simulating trading conditions, backtesting algorithmic trading strategies, and analyzing performance metrics.

## Project Description

This engine provides a robust platform for quantitative trading strategy development and evaluation. Key capabilities include:

- **Data Loading**: Robust CSV parsing with error handling and validation
- **Market Replay**: Iterator-style replay engine supporting both deterministic and realtime simulation modes
- **Strategy Framework**: Extensible strategy base class allowing easy implementation of custom trading algorithms
- **Backtesting Engine**: Complete backtesting infrastructure with position tracking, P&L calculation, and trade execution
- **Performance Metrics**: Comprehensive analytics including Sharpe ratio, win rate, maximum drawdown, and total returns
- **Multithreading Support**: Optional parallel execution for testing multiple strategies or parameter sets concurrently

The architecture is designed for extensibility, allowing developers to easily add new strategies, indicators, and analysis tools. The current implementation includes a Moving Average Crossover strategy as a reference example.

## Build Instructions

### Prerequisites
- C++17 compatible compiler (GCC 7+, Clang 5+, MSVC 2017+)
- Make utility (optional, for automated builds)

### Building the Project

**Using Makefile:**
```bash
make
```

This will compile all source files and create the executable `market_backtester` (or `market_backtester.exe` on Windows).

**Manual Compilation:**
```bash
g++ -std=c++17 -Wall -Wextra -O2 -pthread -Iinclude -c src/*.cpp
g++ -std=c++17 -pthread -o market_backtester *.o
```

**Clean Build Artifacts:**
```bash
make clean
```

## Usage

### Command-Line Options

The program supports various command-line arguments for flexible configuration:

```
-i, --input FILE        Input CSV file path (default: data/sample_ticks.csv)
-t, --threads N         Enable multithreading with N threads (default: 1)
-s, --short N           Short moving average window (default: 5)
-l, --long N            Long moving average window (default: 10)
-o, --output FILE       Output results file (default: results/run_results.txt)
-h, --help              Show help message
```

### Example Commands

**Basic Usage:**
```bash
./market_backtester
```
Runs with default settings: single-threaded mode, 5/10 MA windows, using sample data.

**Custom Input File:**
```bash
./market_backtester -i data/mydata.csv
```

**Multithreaded Execution:**
```bash
./market_backtester --threads 4
```
Runs multiple strategy variants concurrently for faster parameter exploration.

**Custom Strategy Parameters:**
```bash
./market_backtester -s 3 -l 8
```
Tests a Moving Average Crossover strategy with 3-period short MA and 8-period long MA.

**Combined Options:**
```bash
./market_backtester -i data/custom.csv -t 2 -s 7 -l 15 -o results/custom_output.txt
```

### Output

The program generates comprehensive results in both console output and a detailed results file:

**Console Output:**
- Configuration summary
- Trading signals generated during backtest
- Run summary with key statistics
- Performance metrics overview

**Results File (`results/run_results.txt`):**
- Complete backtest summary (P&L, trade count, equity progression)
- Detailed trade history in CSV format
- Equity curve data for visualization
- Comprehensive performance metrics

## Architecture

### Core Components

**DataLoader** (`DataLoader.h/cpp`)
- Handles CSV file parsing with robust error handling
- Validates data integrity and skips malformed rows
- Efficient memory management with capacity reservation

**MarketReplay** (`MarketReplay.h/cpp`)
- Iterator-style API for sequential tick processing
- Supports deterministic (fast) and realtime (delayed) replay modes
- Maintains efficient O(1) access to tick data

**Strategy Framework** (`Strategy.h/cpp`)
- Abstract base class defining strategy interface
- MovingAverageCrossover implementation as reference
- Order generation and position management

**Backtester** (`Backtester.h/cpp`)
- Executes strategies against historical data
- Tracks positions, entry prices, and realized P&L
- Generates trade records and equity curves
- Supports both single-threaded and multithreaded execution

**Metrics Calculator** (`Metrics.h/cpp`)
- Computes performance statistics
- Calculates risk-adjusted returns (Sharpe ratio)
- Analyzes drawdowns and win rates
- Annualizes metrics using standard trading day conventions

**Indicators** (`Indicators.h/cpp`)
- Technical indicator library (SMA, EMA, returns, volatility)
- Efficient single-pass algorithms
- Optimized for performance with reserved vectors

### File Structure

```
.
├── data/
│   └── sample_ticks.csv          # Sample market data (CSV format)
├── include/                       # Header files
│   ├── DataLoader.h              # CSV data loading interface
│   ├── MarketReplay.h            # Market replay engine
│   ├── Strategy.h                # Strategy base class and Order struct
│   ├── Backtester.h              # Backtesting engine
│   ├── Metrics.h                 # Performance metrics calculator
│   └── Indicators.h              # Technical indicators library
├── src/                          # Implementation files
│   ├── main.cpp                  # CLI interface and orchestration
│   └── [Component].cpp           # Implementation files
├── results/                      # Output directory (auto-created)
│   └── run_results.txt           # Backtest results and metrics
├── Makefile                      # Build configuration
└── README.md                     # This file
```

## Extending the Framework

### Adding New Strategies

1. Create a new class inheriting from `Strategy`
2. Implement required methods: `onTick()`, `getOrders()`, `getName()`
3. Add a factory function for easy instantiation
4. Use the factory in `main.cpp` or via command-line configuration

### Adding New Indicators

1. Add function declaration to `Indicators.h` within the `Indicators` namespace
2. Implement in `Indicators.cpp` with efficient algorithms
3. Use in strategies via `Indicators::functionName()`

### Customizing Metrics

The metrics calculator can be extended to include additional statistics such as:
- Sortino ratio
- Calmar ratio
- Maximum adverse excursion
- Trade duration analysis

## Multithreading

The engine supports parallel execution for parameter optimization and strategy comparison:

- Each thread runs an independent backtest with its own strategy instance
- Thread-safe result collection ensures data integrity
- Automatic fallback to sequential execution on platforms without thread support
- Useful for exploring parameter spaces or comparing multiple strategies

## Data Format

Input CSV files should follow this format:
```
timestamp,price,volume
2025-01-01T09:15:00,100.25,1250
2025-01-01T09:16:00,100.32,980
...
```

- **timestamp**: ISO 8601 format (YYYY-MM-DDTHH:MM:SS)
- **price**: Decimal price value
- **volume**: Integer volume value

## Notes

- The sample data contains tick-level data with 1-minute intervals
- Transaction costs are currently set to zero (can be added in strategy execution)
- Results directory is automatically created if it doesn't exist
- The framework is designed for educational and research purposes
- For production use, additional features like slippage modeling, order types, and risk management should be considered

## Troubleshooting

**Build Issues:**
- Ensure C++17 compiler is installed and accessible
- Check that all required headers are in the `include/` directory
- Verify Make is installed (or compile manually)

**Runtime Issues:**
- Verify input CSV file exists and is readable
- Check CSV format matches expected structure (header row, comma-separated)
- Ensure output directory permissions allow file creation

**Performance:**
- For large datasets, consider using multithreading
- Equity curve data can be large; adjust sampling if needed
- Monitor memory usage with very long backtests
