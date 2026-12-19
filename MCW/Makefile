CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra

TARGETS = q1.exe q2.exe q3.exe

all: $(TARGETS)

%.exe: %.cpp
	$(CXX) $(CXXFLAGS) $< -o $@

run1: q1.exe
	./q1.exe

run2: q2.exe
	./q2.exe

run3: q3.exe
	./q3.exe

clean:
	rm -f $(TARGETS)

.PHONY: all clean run1 run2 run3