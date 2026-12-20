#include "BTree.h"
#include <exception>

// TEMP: may be defined by another teammate; remove duplicate on merge
BTree::BTree(std::string filename)
    : fileManager(filename), rootNodeIndex(1) {}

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

// Required free-function wrapper for searching a record by ID.
int SearchARecord(std::string filename, int RecordID) {
    BTree tree(filename);
    return tree.searchRecord(RecordID);
}
