#include "BTree.h"
#include <exception>
#include <iomanip>
#include <iostream>
#include <vector>

BTree::BTree(std::string filename)
    : fileManager(filename), rootNodeIndex(1) {}

void BTree::createIndexFile(int numberOfRecords) {
    fileManager.createFile(numberOfRecords);
}

// Contract:
// Scans valid entries of a NON-LEAF node from left to right (slots 0..4),
// stopping at the first empty slot (key == -1).
// Returns the index (0..4) of the FIRST key with key <= node.getKey(i).
// Returns -1 if `key` is greater than every valid key in the node
// (insert callers can treat -1 as "go to the last valid child and update its separator").
int BTree::findChildPosition(const Node& node, int key) {
    for (int i = 0; i < 5; ++i) {
        int nodeKey = node.getKey(i);
        if (nodeKey == -1) {
            break;  // Trailing slots are empty
        }
        if (key <= nodeKey) {
            return i;
        }
    }
    return -1;
}

// Iterative, read-only search for `recordID` in the Modified B-Tree index.
// Returns the record's byte offset in the data file if found, or -1 otherwise.
int BTree::searchRecord(int recordID) {
    // Negative keys are invalid (-1 is the empty-slot sentinel; 0 is valid).
    if (recordID < 0) {
        return -1;
    }

    try {
        int totalNodes = fileManager.getTotalNodes();
        if (totalNodes <= rootNodeIndex) {
            return -1;
        }

        // After createFile(), node 1 (the root) is still on the free list,
        // so its second int is a next-free pointer rather than a key.
        if (fileManager.getFirstFreeNode() == rootNodeIndex) {
            return -1;
        }

        int currentIndex = rootNodeIndex;
        Node currentNode;

        // Loop at most totalNodes times to guard against corrupt cycles.
        for (int step = 0; step < totalNodes; ++step) {
            fileManager.readNode(currentIndex, currentNode);

            if (currentNode.isLeaf()) {
                // Plain linear scan over the leaf node (independent of Node::searchKey).
                for (int i = 0; i < 5; ++i) {
                    int nodeKey = currentNode.getKey(i);
                    if (nodeKey == -1 || nodeKey > recordID) {
                        return -1;
                    }
                    if (nodeKey == recordID) {
                        return currentNode.getValue(i);
                    }
                }
                return -1;
            }

            // Non-leaf node: follow the first child whose max separator >= recordID.
            int pos = findChildPosition(currentNode, recordID);
            if (pos == -1) {
                return -1;  // Greater than every key in the tree
            }

            int childIndex = currentNode.getValue(pos);
            if (childIndex <= 0 || childIndex >= totalNodes) {
                return -1;  // Corrupt child pointer
            }

            currentIndex = childIndex;
        }

        // Exhausted step budget without reaching a leaf (corrupt cycle).
        return -1;
    } catch (const std::exception&) {
        return -1;
    }
}

// Displays every node in the binary index file (header, active nodes, and free list nodes)
// as its 11 stored integers: [Flag | K0 V0 | K1 V1 | K2 V2 | K3 V3 | K4 V4].
void BTree::displayIndexContent() {
    int totalNodes = fileManager.getTotalNodes();
    if (totalNodes <= 0) {
        std::cout << "Index file is empty or cannot be opened.\n";
        return;
    }

    std::cout << "=====================================================================================\n";
    std::cout << std::left << std::setw(6) << "Node"
              << "| " << std::setw(6) << "Flag"
              << "| " << std::setw(12) << "(K0, V0)"
              << "| " << std::setw(12) << "(K1, V1)"
              << "| " << std::setw(12) << "(K2, V2)"
              << "| " << std::setw(12) << "(K3, V3)"
              << "| " << std::setw(12) << "(K4, V4)" << "\n";
    std::cout << "-------------------------------------------------------------------------------------\n";

    try {
        for (int i = 0; i < totalNodes; ++i) {
            std::vector<int> raw = fileManager.readRawNode(i);
            std::cout << std::right << std::setw(4) << i << "  "
                      << "| " << std::setw(4) << raw[0] << "  ";
            for (int slot = 0; slot < 5; ++slot) {
                std::string pairStr = "(" + std::to_string(raw[1 + 2 * slot]) +
                                      ", " + std::to_string(raw[2 + 2 * slot]) + ")";
                std::cout << "| " << std::left << std::setw(12) << pairStr;
            }
            std::cout << "\n";
        }
    } catch (const std::exception& ex) {
        std::cout << "Error reading index file: " << ex.what() << "\n";
    }
    std::cout << "=====================================================================================\n";
}

// Required free-function wrappers (exact Assignment 2 headers)
void CreateIndexFileFile(std::string filename, int numberOfRecords) {
    BTree tree(filename);
    tree.createIndexFile(numberOfRecords);
}

void CreateIndexFile(std::string filename, int numberOfRecords) {
    CreateIndexFileFile(filename, numberOfRecords);
}

int SearchARecord(std::string filename, int RecordID) {
    BTree tree(filename);
    return tree.searchRecord(RecordID);
}

void DisplayIndexFileContent(std::string filename) {
    BTree tree(filename);
    tree.displayIndexContent();
}
