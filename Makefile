CXX ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic -std=c++17
PYTHON ?= python3
CPPCHECK ?= cppcheck
GCOV ?= gcov

BUILD_DIR ?= build/normal
TARGET ?= vermes

SOURCES := $(filter-out tests/%,$(wildcard *.cpp */*.cpp))
OBJECTS := $(addprefix $(BUILD_DIR)/,$(SOURCES:.cpp=.o))
UNIT_OBJECT := $(BUILD_DIR)/tests/unit_tests.o
UNIT_BINARY := $(BUILD_DIR)/unit_tests

.PHONY: all test lint coverage coverage-run clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(LDFLAGS) $(EXTRA_FLAGS) $^ $(LDLIBS) -o $@

$(UNIT_BINARY): $(filter-out $(BUILD_DIR)/main.o,$(OBJECTS)) $(UNIT_OBJECT)
	$(CXX) $(LDFLAGS) $(EXTRA_FLAGS) $^ $(LDLIBS) -o $@

$(BUILD_DIR)/%.o: %.cpp
	mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(EXTRA_FLAGS) $(INCLUDES) -I. -MMD -MP -c $< -o $@

test: $(TARGET) $(UNIT_BINARY)
	$(PYTHON) tests/test_cli.py $(TARGET) $(UNIT_BINARY)

lint:
	$(CPPCHECK) --std=c++17 --enable=warning,performance --check-level=exhaustive --error-exitcode=1 -I. $(SOURCES) tests

coverage:
	$(MAKE) BUILD_DIR=build/coverage TARGET=build/coverage/vermes EXTRA_FLAGS="-O0 -g --coverage" coverage-run

coverage-run: $(TARGET) $(UNIT_BINARY)
	find $(BUILD_DIR) -name '*.gcda' -type f -delete
	$(PYTHON) tests/test_cli.py $(TARGET) $(UNIT_BINARY)
	$(PYTHON) tests/check_coverage.py "$(GCOV)" 90 $(OBJECTS)

clean:
	rm -rf build
	rm -f vermes

-include $(OBJECTS:.o=.d) $(UNIT_OBJECT:.o=.d)
