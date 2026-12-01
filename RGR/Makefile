CXX       := g++
WINDRES   := windres
SRC_DIR   := src
RES_DIR   := res
BUILD_DIR := build

CXXFLAGS  := -std=c++17 -DUNICODE -D_UNICODE -Wall -Wextra -O2 -I$(SRC_DIR)
LDFLAGS   := -municode -mwindows -static -static-libgcc -static-libstdc++
LIBS      := -lgdi32 -luser32 -lcomdlg32

TARGET    := RGR3D.exe

SOURCES   := $(SRC_DIR)/RGR.cpp \
             $(SRC_DIR)/math3d.cpp \
             $(SRC_DIR)/camera.cpp \
             $(SRC_DIR)/mesh.cpp \
             $(SRC_DIR)/obj_loader.cpp \
             $(SRC_DIR)/scene.cpp \
             $(SRC_DIR)/renderer.cpp \
             $(SRC_DIR)/diagnostics.cpp

OBJECTS   := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SOURCES))
RES_OBJ   := $(BUILD_DIR)/resource.res.o

HEADERS   := $(SRC_DIR)/resource.h \
             $(SRC_DIR)/math3d.h \
             $(SRC_DIR)/camera.h \
             $(SRC_DIR)/mesh.h \
             $(SRC_DIR)/obj_loader.h \
             $(SRC_DIR)/scene.h \
             $(SRC_DIR)/renderer.h \
             $(SRC_DIR)/diagnostics.h

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(OBJECTS) $(RES_OBJ)
	$(CXX) $(OBJECTS) $(RES_OBJ) -o $@ $(LDFLAGS) $(LIBS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp $(HEADERS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(RES_OBJ): $(RES_DIR)/resource.rc $(SRC_DIR)/resource.h | $(BUILD_DIR)
	$(WINDRES) -I$(SRC_DIR) $< -O coff -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR) $(TARGET)