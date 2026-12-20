# MountainIdiots — builds raylib from the vendored submodule, then the game.

TARGET     := mountainidiots
SRC        := $(wildcard src/*.cpp)
HDR        := $(wildcard src/*.h)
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
    LDLIBS := -lopengl32 -lgdi32 -lwinmm -lws2_32
endif

TEST_TARGET := mountainidiots_tests
TEST_SRC    := $(wildcard tests/*.cpp) $(filter-out src/main.cpp,$(SRC))

.PHONY: all run host join test screens clean distclean

all: $(TARGET)

$(TARGET): $(SRC) $(HDR) $(RAYLIB_LIB)
	$(CXX) $(CXXFLAGS) $(SRC) -o $@ $(RAYLIB_LIB) $(LDLIBS)

$(RAYLIB_LIB):
	@test -f $(RAYLIB_DIR)/raylib.h || (echo "raylib missing: run 'git submodule update --init'" && exit 1)
	$(MAKE) -C $(RAYLIB_DIR) PLATFORM=PLATFORM_DESKTOP

run: $(TARGET)
	./$(TARGET)

# Network co-op on one computer: a host window and a joined window.
host: $(TARGET)
	./$(TARGET) --host

join: $(TARGET)
	./$(TARGET) --join 127.0.0.1

# Builds the tests (everything in src/ except main.cpp) and runs them.
# Always rebuilds, so a test run never uses stale code.
test: $(RAYLIB_LIB)
	$(CXX) $(CXXFLAGS) $(TEST_SRC) -o $(TEST_TARGET) $(RAYLIB_LIB) $(LDLIBS)
	./$(TEST_TARGET)

# Screenshots of every screen in screens/ (+ screens/_all.png on one sheet): check the UI
# after every change. Runs in a hidden window.
screens: $(RAYLIB_LIB)
	@mkdir -p screens
	$(CXX) $(CXXFLAGS) $(filter-out src/main.cpp,$(SRC)) -Isrc tools/screens.cpp -o screens/screens $(RAYLIB_LIB) $(LDLIBS)
	./screens/screens
	@mv [0-9][0-9]_*.png screens/   # raylib saves screenshots in the current folder
	python3 tools/contact_sheet.py screens/_all.png 4 4 $$(ls screens/[0-9]*.png)
	@echo "screens/_all.png"

clean:
	rm -rf $(TARGET) $(TEST_TARGET) build

# Also rebuilds raylib next time
distclean: clean
	$(MAKE) -C $(RAYLIB_DIR) clean
