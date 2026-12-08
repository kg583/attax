
CXX = g++
CXXFLAGS = -O3 -Wall -Wextra -Wpedantic

TARGET = attax

all: $(TARGET)

$(TARGET): main.cpp crammer.cpp ops.cpp params.h state.h
	$(CXX) $(CXXFLAGS) main.cpp crammer.cpp ops.cpp -o $(TARGET) -lm

clean:
	$(RM) $(TARGET)

run:
	$(MAKE) clean
	$(MAKE) $(TARGET)
	./$(TARGET)

.PHONY: all clean run
