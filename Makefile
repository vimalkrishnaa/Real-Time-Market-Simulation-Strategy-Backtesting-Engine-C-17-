CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -pthread
INCLUDES = -Iinclude
SRCDIR = src
OBJDIR = obj
BINDIR = .

# Source files
SOURCES = $(wildcard $(SRCDIR)/*.cpp)
OBJECTS = $(SOURCES:$(SRCDIR)/%.cpp=$(OBJDIR)/%.o)
TARGET = market_backtester

# Default target
all: $(BINDIR)/$(TARGET)

# Create object directory
$(OBJDIR):
	mkdir -p $(OBJDIR)

# Compile source files to object files
$(OBJDIR)/%.o: $(SRCDIR)/%.cpp | $(OBJDIR)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Link object files to create executable
$(BINDIR)/$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJECTS)

# Run the program with sample data
run: $(BINDIR)/$(TARGET)
	./$(BINDIR)/$(TARGET)

# Clean build artifacts
clean:
	rm -rf $(OBJDIR)
	rm -f $(BINDIR)/$(TARGET)
	rm -f $(BINDIR)/$(TARGET).exe

# Phony targets
.PHONY: all clean run
