# Written with the help of Claude (Anthropic's AI assistant). See README.md, "AI assistance".
# Build without CMake (macOS / Linux, or Windows with MinGW):
#   make          the terminal game (./cau)
#   make test     build and run the native tests
#   make single   regenerate the one-file version, cau_semester_survivor.cpp
#   make clean
CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic

CORE := core/json.cpp data/game_data.cpp \
        rules/stages.cpp rules/grades.cpp rules/tics.cpp map/campus_map.cpp \
        units/arena.cpp units/player.cpp units/papers.cpp units/boss.cpp \
        units/weapons.cpp units/pickups.cpp units/hazards.cpp
TERMINAL := ui/terminal.cpp ui/text.cpp ui/save.cpp skin/glyphs.cpp skin/renderer.cpp \
            game/game.cpp game/dialogue.cpp game/stage.cpp game/results.cpp game/main.cpp
HEADERS := $(wildcard */*.hpp)

cau: $(CORE) $(TERMINAL) $(HEADERS)
	$(CXX) $(CXXFLAGS) -I. $(CORE) $(TERMINAL) -o $@

cau_tests: $(CORE) tests/tests.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -Wno-format-zero-length -I. -DCAU_DATA_DIR='"$(abspath ../src/data)"' $(CORE) tests/tests.cpp -o $@

test: cau_tests
	./cau_tests

single:
	python3 tools/make_single_file.py

clean:
	rm -f cau cau_tests

.PHONY: test single clean
