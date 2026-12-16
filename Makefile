
CXX = g++
CXXFLAGS = -O3 -Wall -Wextra -Wpedantic -Wno-format -std=c++20

TARGET = attax
SOURCES = $(wildcard src/*.cpp)
HEADERS = params.h $(wildcard src/*.h)

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CXX) -I . -I src $(CXXFLAGS) $(SOURCES) -o $(TARGET) -lm

clean:
	$(RM) $(TARGET)

run:
	$(MAKE) clean
	$(MAKE) $(TARGET)
	./$(TARGET)

.PHONY: all clean run
