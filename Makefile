# ========================
# Project Paths
# ========================
PROJECTV_DIR := /home/amartin/Development/CPP/ProjectV
INCLUDE_DIRS := \
    -I$(PROJECTV_DIR)/include \
    -I$(PROJECTV_DIR)/external/spdlog/include \
    -I$(PROJECTV_DIR)/external/json/include \
    -I$(PROJECTV_DIR)/external/glm

LIB_DIR := -L$(PROJECTV_DIR)/lib

# ========================
# Libraries
# ========================
USED_LIBRARIES := \
    -lprojectV-ecs \
    -lprojectV-fbo \
    -lprojectV-render \
    -lprojectV-shader \
    -lprojectV-uniforms \
    -lprojectV-user_input \
    -lprojectV-window \
    -lprojectV-scene \
    -lprojectV-lod \
    -lprojectV-voxel_io \
    -lprojectV-voxel_management \
    -lprojectV-voxel_math \
	-lprojectV-math \
    -lGLEW -lglfw -lGL

# ========================
# Compiler and Flags
# ========================
CXX ?= g++
CXXFLAGS := -O3 -fopenmp $(INCLUDE_DIRS)
LDFLAGS := $(LIB_DIR) $(USED_LIBRARIES)

# ========================
# Targets
# ========================
TARGET := main.o
SRC := main.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS)

# ========================
# Clean
# ========================
.PHONY: all clean

clean:
	rm -f $(TARGET)
