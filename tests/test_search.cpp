#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <utility>
#include <vector>
#include "../BTree.h"
#include "../FileManager.h"
#include "../Node.h"

// Not yet declared in BTree.h (Person 6 will add it)
int SearchARecord(std::string filename, int RecordID);

static int passed = 0;
static int failed = 0;

#define CHECK(expr)                                                          \
    do {                                                                     \
        if (expr) {                                                          \
            ++passed;                                                        \
            std::cout << "[PASS] " << #expr << "\n";                         \
        } else {                                                             \
            ++failed;                                                        \
            std::cout << "[FAIL] " << #expr << " (line " << __LINE__ << ")\n"; \
        }                                                                    \
    } while (0)

static Node makeLeaf(const std::vector<std::pair<int, int>>& entries) {
    Node node;
    node.setIsNonLeaf(false);
    for (size_t i = 0; i < entries.size() && i < 5; ++i) {
        node.setKey(static_cast<int>(i), entries[i].first);
        node.setValue(static_cast<int>(i), entries[i].second);
    }
    return node;
}

static Node makeNonLeaf(const std::vector<std::pair<int, int>>& entries) {
    Node node;
    node.setIsNonLeaf(true);
    for (size_t i = 0; i < entries.size() && i < 5; ++i) {
        node.setKey(static_cast<int>(i), entries[i].first);
        node.setValue(static_cast<int>(i), entries[i].second);
    }
    return node;
}

static std::vector<char> readAllBytes(const std::string& filename) {
    std::ifstream in(filename, std::ios::binary | std::ios::ate);
    std::streamsize size = in.tellg();
    in.seekg(0, std::ios::beg);
    std::vector<char> buffer(static_cast<size_t>(size));
    in.read(buffer.data(), size);
    return buffer;
}

int main() {
    // A. Empty tree
    {
        const std::string f = "tmp_search_empty.bin";
        {
            FileManager fm(f);
            fm.createFile(10);
        }
        BTree tree(f);
        CHECK(tree.searchRecord(5) == -1);
        CHECK(tree.searchRecord(0) == -1);
        CHECK(tree.searchRecord(100) == -1);
        CHECK(tree.searchRecord(-1) == -1);
        std::remove(f.c_str());
    }

    // B. Missing file
    {
        BTree tree("does_not_exist.bin");
        CHECK(tree.searchRecord(5) == -1);
        CHECK(SearchARecord("does_not_exist.bin", 5) == -1);
    }

    // C. Single full leaf root (node 1)
    {
        const std::string f = "tmp_search_single_leaf.bin";
        {
            FileManager fm(f);
            fm.createFile(10);
            fm.writeNode(1, makeLeaf({{3, 12}, {7, 24}, {10, 48}, {14, 72}, {24, 60}}));
            fm.updateFreeListHead(2);
        }
        BTree tree(f);
        CHECK(tree.searchRecord(3) == 12);
        CHECK(tree.searchRecord(7) == 24);
        CHECK(tree.searchRecord(10) == 48);
        CHECK(tree.searchRecord(14) == 72);
        CHECK(tree.searchRecord(24) == 60);
        CHECK(tree.searchRecord(0) == -1);
        CHECK(tree.searchRecord(5) == -1);
        CHECK(tree.searchRecord(11) == -1);
        CHECK(tree.searchRecord(25) == -1);
        CHECK(tree.searchRecord(100) == -1);
        std::remove(f.c_str());
    }

    // D. Two levels
    {
        const std::string f = "tmp_search_two_levels.bin";
        {
            FileManager fm(f);
            fm.createFile(10);
            fm.writeNode(1, makeNonLeaf({{10, 2}, {24, 3}}));
            fm.writeNode(2, makeLeaf({{3, 12}, {7, 24}, {10, 48}}));
            fm.writeNode(3, makeLeaf({{14, 72}, {19, 84}, {24, 60}}));
            fm.updateFreeListHead(4);
        }
        BTree tree(f);
        CHECK(tree.searchRecord(3) == 12);
        CHECK(tree.searchRecord(7) == 24);
        CHECK(tree.searchRecord(10) == 48);
        CHECK(tree.searchRecord(14) == 72);
        CHECK(tree.searchRecord(19) == 84);
        CHECK(tree.searchRecord(24) == 60);
        CHECK(tree.searchRecord(11) == -1);
        CHECK(tree.searchRecord(8) == -1);
        CHECK(tree.searchRecord(25) == -1);
        CHECK(tree.searchRecord(0) == -1);
        std::remove(f.c_str());
    }

    // E. Three levels (assignment's final example, TA-corrected offset 96 for key 30)
    {
        const std::string f = "tmp_search_three_levels.bin";
        {
            FileManager fm(f);
            fm.createFile(10);
            fm.writeNode(1, makeNonLeaf({{10, 8}, {30, 9}}));
            fm.writeNode(8, makeNonLeaf({{2, 2}, {5, 7}, {10, 4}}));
            fm.writeNode(9, makeNonLeaf({{15, 3}, {18, 5}, {30, 6}}));
            fm.writeNode(2, makeLeaf({{0, 276}, {1, 120}, {2, 144}}));
            fm.writeNode(7, makeLeaf({{3, 12}, {4, 192}, {5, 132}}));
            fm.writeNode(4, makeLeaf({{6, 180}, {7, 24}, {8, 156}, {9, 168}, {10, 48}}));
            fm.writeNode(3, makeLeaf({{11, 204}, {12, 216}, {13, 228}, {14, 72}, {15, 108}}));
            fm.writeNode(5, makeLeaf({{16, 264}, {17, 240}, {18, 252}}));
            fm.writeNode(6, makeLeaf({{19, 84}, {24, 60}, {30, 96}}));
            fm.updateFreeListHead(-1);
        }

        std::vector<char> bytesBefore = readAllBytes(f);

        BTree tree(f);
        const std::vector<std::pair<int, int>> expected = {
            {0, 276}, {1, 120}, {2, 144},
            {3, 12},  {4, 192}, {5, 132},
            {6, 180}, {7, 24},  {8, 156}, {9, 168}, {10, 48},
            {11, 204}, {12, 216}, {13, 228}, {14, 72}, {15, 108},
            {16, 264}, {17, 240}, {18, 252},
            {19, 84}, {24, 60}, {30, 96}
        };
        for (const auto& kv : expected) {
            CHECK(tree.searchRecord(kv.first) == kv.second);
        }

        // Wrapper smoke check
        CHECK(SearchARecord(f, 0) == 276);
        CHECK(SearchARecord(f, 30) == 96);
        CHECK(SearchARecord(f, 25) == -1);

        const std::vector<int> missing = {20, 21, 25, 31, 100, -1, -5};
        for (int key : missing) {
            CHECK(tree.searchRecord(key) == -1);
        }

        std::vector<char> bytesAfter = readAllBytes(f);
        CHECK(bytesBefore == bytesAfter);

        std::remove(f.c_str());
    }

    std::cout << "\nSummary: " << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
