CXX       := g++
WINDRES   := windres

BUILD_DIR := build
CXXFLAGS  := -std=c++17 -DUNICODE -D_UNICODE -Wall -Wextra -O2 -Isrc/common -Isrc/Lab6
LDFLAGS   := -municode -mwindows -static -static-libgcc -static-libstdc++
LIBS      := -lgdi32 -luser32

TARGETS   := Lab6.exe Object2.exe Object3.exe

all: $(TARGETS)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# 1. Менеджер Lab6.exe
$(BUILD_DIR)/Lab6.o: src/Lab6/Lab6.cpp src/common/ipc_protocol.h src/Lab6/resource.h | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/Lab6_res.o: src/Lab6/resource.rc src/Lab6/resource.h | $(BUILD_DIR)
	$(WINDRES) -Isrc/Lab6 $< -O coff -o $@

Lab6.exe: $(BUILD_DIR)/Lab6.o $(BUILD_DIR)/Lab6_res.o
	$(CXX) $^ -o $@ $(LDFLAGS) $(LIBS)

# 2. Генератор вектора Object2.exe
$(BUILD_DIR)/Object2.o: src/Object2/Object2.cpp src/common/ipc_protocol.h | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

Object2.exe: $(BUILD_DIR)/Object2.o
	$(CXX) $^ -o $@ $(LDFLAGS) $(LIBS)

# 3. Графік Object3.exe
$(BUILD_DIR)/Object3.o: src/Object3/Object3.cpp src/common/ipc_protocol.h | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

Object3.exe: $(BUILD_DIR)/Object3.o
	$(CXX) $^ -o $@ $(LDFLAGS) $(LIBS)

clean:
	rm -rf $(BUILD_DIR) $(TARGETS)

.PHONY: all clean