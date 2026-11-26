CXX ?= g++
CXXFLAGS ?= -O3
BUILD ?= build
COMMON := -std=c++17 -Wall -Wextra -Wpedantic -ffp-contract=off $(CXXFLAGS)
SCALAR_FLAGS := $(if $(findstring clang,$(shell $(CXX) --version | head -1)),-fno-vectorize -fno-slp-vectorize,-fno-tree-vectorize)
OBJECTS := $(addprefix $(BUILD)/,main.o scalar.o simd.o)
.PHONY: all test bench clean
all: $(BUILD)/rigid-cloud
$(BUILD):
	mkdir -p $@
$(BUILD)/scalar.o: src/scalar.cpp include/rigid.hpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(COMMON) $(SCALAR_FLAGS) -Iinclude -c $< -o $@
$(BUILD)/%.o: src/%.cpp include/rigid.hpp | $(BUILD)
	$(CXX) $(CPPFLAGS) $(COMMON) -Iinclude -c $< -o $@
$(BUILD)/rigid-cloud: $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $(OBJECTS) -o $@
test: $(BUILD)/rigid-cloud
	$(BUILD)/rigid-cloud test
	$(BUILD)/rigid-cloud bench 1009 2
bench: $(BUILD)/rigid-cloud
	$(BUILD)/rigid-cloud bench 4096 1000
	$(BUILD)/rigid-cloud bench 1048576 20
clean:
	rm -rf $(BUILD)
