CXX := g++
CXXFLAGS := -std=c++14 -Wall -Wextra -I.

ifeq ($(OS),Windows_NT)
    EXE := .exe
    RM := del /Q /F
    RUN_PREFIX :=
else
    EXE :=
    RM := rm -f
    RUN_PREFIX := ./
endif

CORE_SRCS := FileManager.cpp BTree.cpp Insert.cpp
TARGET := btree$(EXE)

TEST_NODE := test_node_fix$(EXE)
TEST_SEARCH := test_search$(EXE)
TEST_PERSON5 := test_person5$(EXE)

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): main.cpp $(CORE_SRCS) Node.h FileManager.h BTree.h Insert.h
	$(CXX) $(CXXFLAGS) main.cpp $(CORE_SRCS) -o $(TARGET)

run: $(TARGET)
	$(RUN_PREFIX)$(TARGET)

test: $(TARGET)
	$(CXX) $(CXXFLAGS) tests/test_node_fix.cpp -o $(TEST_NODE)
	$(CXX) $(CXXFLAGS) tests/test_search.cpp $(CORE_SRCS) -o $(TEST_SEARCH)
	$(CXX) $(CXXFLAGS) tests/test_person5.cpp $(CORE_SRCS) -o $(TEST_PERSON5)
	$(RUN_PREFIX)$(TEST_NODE)
	$(RUN_PREFIX)$(TEST_SEARCH)
	$(RUN_PREFIX)$(TEST_PERSON5)
	$(RUN_PREFIX)$(TARGET)

clean:
	-$(RM) $(TARGET) $(TEST_NODE) $(TEST_SEARCH) $(TEST_PERSON5) *.bin
