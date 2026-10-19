CXX      ?= g++
CXXFLAGS ?= -std=c++23 -Wall -Wextra -Wpedantic -Iinclude
LDFLAGS  ?=
LDLIBS   ?=

BUILD_DIR := build/make
SRCS      := $(shell find src -name '*.cc' -type f | sort)
OBJS      := $(patsubst %.cc,$(BUILD_DIR)/%.o,$(SRCS))
TARGET    := $(BUILD_DIR)/nackademin_cpp_ads

TEST_SRCS   := $(filter-out src/main.cc,$(SRCS)) $(wildcard tests/*.cc)
TEST_OBJS   := $(patsubst %.cc,$(BUILD_DIR)/%.o,$(TEST_SRCS))
TEST_TARGET := $(BUILD_DIR)/tests/run_tests

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(BUILD_DIR)/%.o: %.cc
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c -o $@ $<

run: $(TARGET)
	./$(TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

$(TEST_TARGET): $(TEST_OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(LDFLAGS) -o $@ $^ $(LDLIBS)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all run test clean
