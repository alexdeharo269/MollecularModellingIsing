CXX = g++
CXXFLAGS = -std=c++11 -O3 -Wall -Wextra
TARGET = glauber 
SOURCES = Glauber.cpp
N = 16

# -DGRID_SIZE=$(SIZE) creates a macro named GRID_SIZE with the value of SIZE
CXXFLAGS = -std=c++11 -O3 -Wall -N=$(N)


all: $(TARGET)

$(TARGET): $(SOURCES)
	@echo "Compiling with Grid Size = $(SIZE)..."
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SOURCES)

clean:
	rm -f $(TARGET) *.csv

run: $(TARGET)
	./$(TARGET)