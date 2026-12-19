# MountainIdiots — builds raylib from the vendored submodule, then the game.

TARGET     := mountainidiots
SRC        := $(wildcard src/*.cpp)
HDR        := $(wildcard src/*.h)
TEST_SRC   := tests/physics_test.cpp $(filter-out src/main.cpp,$(SRC))
TEST_BIN   := build/physics_test
RAYLIB_DIR := vendor/raylib/src
RAYLIB_LIB := $(RAYLIB_DIR)/libraylib.a

CXX      ?= c++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -isystem $(RAYLIB_DIR)

UNAME := $(shell uname -s)
ifeq ($(UNAME),Darwin)
    LDLIBS := -framework CoreVideo -framework IOKit -framework Cocoa -framework GLUT -framework OpenGL
else ifeq ($(UNAME),Linux)
    LDLIBS := -lGL -lm -lpthread -ldl -lrt -lX11
else
    # Windows (MSYS2 / MinGW)
    TARGET := $(TARGET).exe
    LDLIBS := -lopengl32 -lgdi32 -lwinmm
endif

.PHONY: all run test clean distclean

all: $(TARGET)

$(TARGET): $(SRC) $(HDR) $(RAYLIB_LIB)
	$(CXX) $(CXXFLAGS) $(SRC) -o $@ $(RAYLIB_LIB) $(LDLIBS)

$(RAYLIB_LIB):
	@test -f $(RAYLIB_DIR)/raylib.h || (echo "raylib missing: run 'git submodule update --init'" && exit 1)
	$(MAKE) -C $(RAYLIB_DIR) PLATFORM=PLATFORM_DESKTOP

run: $(TARGET)
	./$(TARGET)

# Headless physics tests (no window)
test: $(TEST_BIN)
	./$(TEST_BIN)

$(TEST_BIN): $(TEST_SRC) $(HDR) $(RAYLIB_LIB)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $(TEST_SRC) -o $@ $(RAYLIB_LIB) $(LDLIBS)

clean:
	rm -rf $(TARGET) build

# Also rebuilds raylib next time
distclean: clean
	$(MAKE) -C $(RAYLIB_DIR) clean
