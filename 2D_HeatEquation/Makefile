CXX := mpic++
CXXFLAGS ?= -O3 -DNDEBUG -std=c++17 -Wall -Wextra
CPPFLAGS ?= -Iinclude -DOMPI_SKIP_MPICXX
LDFLAGS ?=

BUILD_DIR := build
COMMON_OBJS := \
	$(BUILD_DIR)/config.o \
	$(BUILD_DIR)/heat_common.o \
	$(BUILD_DIR)/csv_writer.o
MPI_OBJS := $(COMMON_OBJS) $(BUILD_DIR)/decomposition.o

.PHONY: all clean test correctness dirs

all: dirs $(BUILD_DIR)/heat_seq $(BUILD_DIR)/heat_mpi_blocking $(BUILD_DIR)/heat_mpi_nonblocking

dirs:
	mkdir -p $(BUILD_DIR) results/csv results/logs results/figures results/snapshots

$(BUILD_DIR)/config.o: src/common/config.cpp include/config.hpp | dirs
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/heat_common.o: src/common/heat_common.cpp include/heat_common.hpp include/grid.hpp include/config.hpp | dirs
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/csv_writer.o: src/common/csv_writer.cpp include/csv_writer.hpp include/heat_common.hpp | dirs
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/decomposition.o: src/common/decomposition.cpp include/decomposition.hpp | dirs
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/heat_seq: src/heat_seq.cpp $(COMMON_OBJS) | dirs
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(COMMON_OBJS) $(LDFLAGS) -o $@

$(BUILD_DIR)/heat_mpi_blocking: src/heat_mpi_blocking.cpp $(MPI_OBJS) | dirs
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(MPI_OBJS) $(LDFLAGS) -o $@

$(BUILD_DIR)/heat_mpi_nonblocking: src/heat_mpi_nonblocking.cpp $(MPI_OBJS) | dirs
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< $(MPI_OBJS) $(LDFLAGS) -o $@

correctness: all
	./scripts/run_correctness.sh

test: correctness

clean:
	rm -rf $(BUILD_DIR)
