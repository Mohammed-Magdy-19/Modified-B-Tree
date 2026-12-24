#include "BTree.h"
#include "Insert.h"

#include <cstdio>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace {

int g_passed = 0;
int g_failed = 0;

void check(bool condition, const std::string& label) {
    if (condition) {
        ++g_passed;
        std::cout << "  [PASS] " << label << "\n";
    } else {
        ++g_failed;
        std::cout << "  [FAIL] " << label << "\n";
    }
}

void runAutomatedTests() {
    const std::string indexFile = "btree_index.bin";
    const int totalNodes = 10;

    std::cout << "=== Modified B-Tree Complete Workflow Test Suite ===\n\n";

    // 1. Create Index File & verify empty state
    std::cout << "[1] Create Index File (10 nodes) & Empty Tree Checks\n";
    CreateIndexFileFile(indexFile, totalNodes);
    check(SearchARecord(indexFile, 3) == -1, "Search in empty tree returns -1");
    check(SearchARecord(indexFile, 0) == -1, "Search for key 0 in empty tree returns -1");
    check(InsertNewRecordAtIndex(indexFile, -1, 12) == -1, "Reject negative key (-1)");
    check(InsertNewRecordAtIndex(indexFile, 5, -1) == -1, "Reject negative byte offset (-1)");
    std::cout << "\nInitial Empty Index File:\n";
    DisplayIndexFileContent(indexFile);

    // 2. Basic Leaf Insertions (no split yet, 5 keys)
    std::cout << "\n[2] Basic Leaf Insertions (First 5 Records)\n";
    const std::vector<std::pair<int, int>> firstFive = {
        {3, 12}, {7, 24}, {10, 48}, {24, 60}, {14, 72}
    };
    for (const auto& rec : firstFive) {
        int nodeIdx = InsertNewRecordAtIndex(indexFile, rec.first, rec.second);
        check(nodeIdx == 1, "Insert (" + std::to_string(rec.first) + ", " +
                            std::to_string(rec.second) + ") into root leaf (node 1)");
    }
    check(InsertNewRecordAtIndex(indexFile, 10, 999) == -1, "Reject duplicate key (10)");
    for (const auto& rec : firstFive) {
        check(SearchARecord(indexFile, rec.first) == rec.second,
              "Search key " + std::to_string(rec.first) + " == " + std::to_string(rec.second));
    }
    check(SearchARecord(indexFile, 11) == -1, "Search missing key 11 returns -1");
    std::cout << "\nAfter First 5 Insertions (Full Root Leaf):\n";
    DisplayIndexFileContent(indexFile);

    // 3. Root Leaf Split (6th insertion)
    std::cout << "\n[3] Root Leaf Split (6th Record: key=19, offset=84)\n";
    int splitNode = InsertNewRecordAtIndex(indexFile, 19, 84);
    check(splitNode > 1, "6th insertion triggers root leaf split (node " + std::to_string(splitNode) + ")");
    check(SearchARecord(indexFile, 19) == 84, "Search key 19 == 84 after split");
    std::cout << "\nAfter Root Leaf Split:\n";
    DisplayIndexFileContent(indexFile);

    // 4. Remaining Sequence (Leaf Splits, Redistribution, Internal Split, New Root Level)
    std::cout << "\n[4] FullAssignment Sequence (Remaining 16 Records -> 3-Level Tree)\n";
    const std::vector<std::pair<int, int>> remaining = {
        {30, 96}, {15, 108}, {1, 120}, {5, 132}, {2, 144},
        {8, 156}, {9, 168}, {6, 180}, {4, 192}, {11, 204},
        {12, 216}, {13, 228}, {17, 240}, {18, 252}, {16, 264},
        {0, 276}
    };
    for (const auto& rec : remaining) {
        int nodeIdx = InsertNewRecordAtIndex(indexFile, rec.first, rec.second);
        check(nodeIdx > 0, "Insert (" + std::to_string(rec.first) + ", " +
                           std::to_string(rec.second) + ") -> node " + std::to_string(nodeIdx));
    }

    std::cout << "\nFinal Index File Content (22 Records, 3 Levels):\n";
    DisplayIndexFileContent(indexFile);

    // 5. Verify Search for ALL 22 Inserted Keys + Missing Keys
    std::cout << "\n[5] Verify All 22 Keys & Missing Keys\n";
    std::vector<std::pair<int, int>> allRecords = firstFive;
    allRecords.push_back({19, 84});
    allRecords.insert(allRecords.end(), remaining.begin(), remaining.end());

    for (const auto& rec : allRecords) {
        check(SearchARecord(indexFile, rec.first) == rec.second,
              "Search key " + std::to_string(rec.first) + " == " + std::to_string(rec.second));
    }

    const std::vector<int> missingKeys = {-5, -1, 20, 21, 25, 31, 100};
    for (int key : missingKeys) {
        check(SearchARecord(indexFile, key) == -1,
              "Search missing key " + std::to_string(key) + " returns -1");
    }

    // 6. Full Index File Overflow Check (free list exhausted)
    std::cout << "\n[6] Exhausted Free List Check\n";
    check(InsertNewRecordAtIndex(indexFile, 99, 990) == -1 || SearchARecord(indexFile, 99) == 990,
          "Graceful handling when free list is exhausted");

    std::remove(indexFile.c_str());

    std::cout << "\n==================================================\n";
    std::cout << "Workflow Test Summary: " << g_passed << " passed, " << g_failed << " failed.\n";
    std::cout << "==================================================\n";
}

void runInteractiveMenu() {
    std::string filename = "interactive_index.bin";
    int choice = -1;

    while (choice != 0) {
        std::cout << "\n--- Modified B-Tree Menu (" << filename << ") ---\n"
                  << "1. Create Index File\n"
                  << "2. Insert Record (Key, ByteOffset)\n"
                  << "3. Search Record (Key)\n"
                  << "4. Display Index File Content\n"
                  << "5. Run Automated Workflow Tests\n"
                  << "0. Exit\n"
                  << "Choice: ";
        if (!(std::cin >> choice)) {
            break;
        }

        if (choice == 1) {
            int n = 10;
            std::cout << "Enter filename (default " << filename << "): ";
            std::cin >> filename;
            std::cout << "Enter number of nodes (e.g., 10): ";
            std::cin >> n;
            CreateIndexFileFile(filename, n);
            std::cout << "Created index file '" << filename << "' with " << n << " nodes.\n";
        } else if (choice == 2) {
            int key = 0, offset = 0;
            std::cout << "Enter Key and ByteOffset: ";
            std::cin >> key >> offset;
            int nodeIdx = InsertNewRecordAtIndex(filename, key, offset);
            if (nodeIdx > 0) {
                std::cout << "Inserted key " << key << " at node " << nodeIdx << ".\n";
            } else {
                std::cout << "Insertion failed (duplicate, invalid input, or full index).\n";
            }
        } else if (choice == 3) {
            int key = 0;
            std::cout << "Enter Key to search: ";
            std::cin >> key;
            int offset = SearchARecord(filename, key);
            if (offset != -1) {
                std::cout << "Found key " << key << " -> ByteOffset = " << offset << ".\n";
            } else {
                std::cout << "Key " << key << " not found (-1).\n";
            }
        } else if (choice == 4) {
            DisplayIndexFileContent(filename);
        } else if (choice == 5) {
            runAutomatedTests();
        }
    }
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--interactive") {
        runInteractiveMenu();
        return 0;
    }

    runAutomatedTests();
    return g_failed == 0 ? 0 : 1;
}
