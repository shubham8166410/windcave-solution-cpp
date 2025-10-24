CXX ?= clang++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra -pedantic
SRC_Q1 = Q1_FileIndexer.cpp
SRC_Q3 = Q3_StateMachine.cpp
TESTS = tests/test_q1_indexer.cpp tests/test_q2_profiler.cpp tests/test_q3_statemachine.cpp tests/main.cpp

.PHONY: all demos tests clean
all: demos tests
demos: q2_demo q3_demo
q2_demo: Q2_Demo.cpp $(SRC_Q1)
	$(CXX) $(CXXFLAGS) Q2_Demo.cpp $(SRC_Q1) -o q2_demo
q3_demo: Q3_Demo.cpp $(SRC_Q3)
	$(CXX) $(CXXFLAGS) Q3_Demo.cpp $(SRC_Q3) -o q3_demo
tests: $(SRC_Q1) $(SRC_Q3) $(TESTS)
	$(CXX) $(CXXFLAGS) $(SRC_Q1) $(SRC_Q3) $(TESTS) -o run_tests
clean:
	rm -f q2_demo q3_demo run_tests

help:
	@echo "Available targets:"
	@echo "  make tests     - build unit test runner (run_tests)"
	@echo "  make demos     - build q2_demo and q3_demo"
	@echo "  make all       - build both demos and tests"
	@echo "  make clean     - remove built binaries"
