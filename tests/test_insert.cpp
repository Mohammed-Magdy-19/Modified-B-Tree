#include <cstdio>
#include <iostream>
#include <string>
#include <utility>
#include <vector>
#include "../Insert.h"
#include "../BTree.h"
#include "../FileManager.h"
#include "../Node.h"

static int passed = 0;
static int failed = 0;

#define CHECK(condition) do { \
    if (condition) { \
        ++passed; \
        std::cout << "[PASS] " << #condition << "\n"; \
    } else { \
        ++failed; \
        std::cout << "[FAIL] " << #condition << " (line " << __LINE__ << ")\n"; \
    } \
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

int main() {
    {
        const std::string file = "person4_empty_tree.bin";
        {
            FileManager manager(file);
            manager.createFile(10);
        }
        CHECK(InsertNewRecordAtIndex(file, 3, 12) == 1);
        CHECK(InsertNewRecordAtIndex(file, 7, 24) == 1);
        CHECK(InsertNewRecordAtIndex(file, 10, 48) == 1);
        CHECK(InsertNewRecordAtIndex(file, 14, 72) == 1);
        CHECK(InsertNewRecordAtIndex(file, 24, 60) == 1);
        {
            FileManager manager(file);
            Node root;
            manager.readNode(1, root);
            CHECK(root.isLeaf());
            CHECK(root.getValidCount() == 5);
            CHECK(root.getKey(0) == 3 && root.getValue(0) == 12);
            CHECK(root.getKey(1) == 7 && root.getValue(1) == 24);
            CHECK(root.getKey(2) == 10 && root.getValue(2) == 48);
            CHECK(root.getKey(3) == 14 && root.getValue(3) == 72);
            CHECK(root.getKey(4) == 24 && root.getValue(4) == 60);

            // 6th insert overflows the full root leaf, so it splits: root becomes a
            // non-leaf with separators (10, node2) and (30, node3); key 30 lands in node 3.
            CHECK(InsertNewRecordAtIndex(file, 30, 96) == 3);
            manager.readNode(1, root);
            CHECK(root.getValidCount() == 2);
        }

        std::remove(file.c_str());
    }

    {
        const std::string file = "person4_sorted_leaf.bin";
        {
            FileManager manager(file);
            manager.createFile(10);
            manager.writeNode(1, makeLeaf({{3, 30}, {7, 70}, {10, 100}}));
            manager.updateFreeListHead(2);
        }

        CHECK(InsertNewRecordAtIndex(file, 5, 50) == 1);
        CHECK(InsertNewRecordAtIndex(file, 0, 5) == 1);

        {
            FileManager manager(file);
            Node root;
            manager.readNode(1, root);
            CHECK(root.getKey(0) == 0 && root.getValue(0) == 5);
            CHECK(root.getKey(1) == 3 && root.getValue(1) == 30);
            CHECK(root.getKey(2) == 5 && root.getValue(2) == 50);
            CHECK(root.getKey(3) == 7 && root.getValue(3) == 70);
            CHECK(root.getKey(4) == 10 && root.getValue(4) == 100);
            CHECK(InsertNewRecordAtIndex(file, 7, 777) == -1);
        }

        std::remove(file.c_str());
    }

    {
        const std::string file = "person4_internal_node.bin";
        {
            FileManager manager(file);
            manager.createFile(10);
            manager.writeNode(1, makeNonLeaf({{10, 2}, {20, 3}}));
            manager.writeNode(2, makeLeaf({{3, 12}, {7, 24}, {10, 48}}));
            manager.writeNode(3, makeLeaf({{14, 72}, {19, 84}}));
            manager.updateFreeListHead(4);
        }

        CHECK(InsertNewRecordAtIndex(file, 15, 150) == 3);
        CHECK(InsertNewRecordAtIndex(file, 25, 250) == 3);

        {
            FileManager manager(file);
            Node rightLeaf;
            Node root;
            manager.readNode(3, rightLeaf);
            manager.readNode(1, root);

            CHECK(rightLeaf.getKey(0) == 14);
            CHECK(rightLeaf.getKey(1) == 15);
            CHECK(rightLeaf.getKey(2) == 19);
            CHECK(rightLeaf.getKey(3) == 25);
            CHECK(root.getKey(0) == 10);
            CHECK(root.getKey(1) == 25);
        }

        std::remove(file.c_str());
    }

    {
        const std::string file = "person4_invalid_input.bin";
        {
            FileManager manager(file);
            manager.createFile(10);
        }
        CHECK(InsertNewRecordAtIndex(file, -1, 12) == -1);
        CHECK(InsertNewRecordAtIndex(file, 3, -1) == -1);
        std::remove(file.c_str());
    }

    std::cout << "\nSummary: " << passed << " passed, "
              << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
