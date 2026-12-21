#include "Insert.h"
#include "BTree.h"
#include "FileManager.h"
#include "Node.h"
#include <exception>
#include <string>
#include <vector>
using namespace std;
static const int ROOT_NODE_INDEX = 1;

static int findInsertionChildPosition(const Node& node, int key) {
    int lastValidPosition = -1;
    for (int i = 0; i < 5; ++i) {
        const int separator = node.getKey(i);
        if (separator == -1) {
            break;
        }
        lastValidPosition = i;
        if (key <= separator) {
            return i;
        }
    }
    return lastValidPosition;
}

static bool initializeRootIfNeeded(FileManager& fileManager) {
    if (fileManager.getFirstFreeNode() != ROOT_NODE_INDEX) {
        return true;
    }
    Node freeRoot;
    fileManager.readNode(ROOT_NODE_INDEX, freeRoot);
    const int nextFreeNode = freeRoot.getKey(0);
    fileManager.updateFreeListHead(nextFreeNode);
    Node emptyRoot;
    emptyRoot.setIsNonLeaf(false);
    fileManager.writeNode(ROOT_NODE_INDEX, emptyRoot);
    return true;
}

static int findChildSlot(const Node& parent, int childIndex) {
    for (int i = 0; i < 5; ++i) {
        if (parent.getKey(i) == -1) {
            break;
        }
        if (parent.getValue(i) == childIndex) {
            return i;
        }
    }
    return -1;
}

int BTree::insertRecord(int key, int byteOffset) {
    if (key < 0 || byteOffset < 0) {
        return -1;
    }
    try {
        const int totalNodes = fileManager.getTotalNodes();
        if (totalNodes <= ROOT_NODE_INDEX) {
            return -1;
        }
        if (!initializeRootIfNeeded(fileManager)) {
            return -1;
        }
        vector<int> path;
        int currentIndex = rootNodeIndex;
        Node currentNode;
        bool reachedLeaf = false;

        for (int step = 0; step < totalNodes; ++step) {
            if (currentIndex <= 0 || currentIndex >= totalNodes) {
                return -1;
            }
            fileManager.readNode(currentIndex, currentNode);
            path.push_back(currentIndex);

            if (currentNode.isLeaf()) {
                reachedLeaf = true;
                break;
            }
            const int childPosition = findInsertionChildPosition(currentNode, key);
            if (childPosition == -1) {
                return -1;
            }
            const int childIndex = currentNode.getValue(childPosition);
            if (childIndex <= 0 || childIndex >= totalNodes) {
                return -1;
            }
            currentIndex = childIndex;
        }
        if (!reachedLeaf || path.empty()) {
            return -1;
        }
        const int leafIndex = path.back();
        Node leaf;
        fileManager.readNode(leafIndex, leaf);
        if (!leaf.isLeaf()) {
            return -1;
        }
        for (int i = 0; i < 5; ++i) {
            const int existingKey = leaf.getKey(i);
            if (existingKey == -1) {
                break;
            }
            if (existingKey == key) {
                return -1;
            }
        }

        if (leaf.isFull()) {
            return -1;
        }
        int oldMaximum = -1;
        for (int i = 0; i < 5; ++i) {
            if (leaf.getKey(i) == -1) {
                break;
            }
            oldMaximum = leaf.getKey(i);
        }
        leaf.insertSorted(key, byteOffset);
        fileManager.writeNode(leafIndex, leaf);
        int newMaximum = -1;
        for (int i = 0; i < 5; ++i) {
            if (leaf.getKey(i) == -1) {
                break;
            }
            newMaximum = leaf.getKey(i);
        }
        if (newMaximum > oldMaximum && path.size() > 1) {
            int childIndex = leafIndex;
            for (int level = static_cast<int>(path.size()) - 2;level >= 0; --level) {
                const int parentIndex = path[level];
                Node parent;
                fileManager.readNode(parentIndex, parent);
                const int childSlot = findChildSlot(parent, childIndex);
                if (childSlot == -1) {
                    return -1;
                }
                int oldParentMaximum = -1;
                for (int i = 0; i < 5; ++i) {
                    if (parent.getKey(i) == -1) {
                        break;
                    }
                    oldParentMaximum = parent.getKey(i);
                }
                parent.setKey(childSlot, newMaximum);
                fileManager.writeNode(parentIndex, parent);
                int newParentMaximum = -1;
                for (int i = 0; i < 5; ++i) {
                    if (parent.getKey(i) == -1) {
                        break;
                    }
                    newParentMaximum = parent.getKey(i);
                }
                if (newParentMaximum == oldParentMaximum) {
                    break;
                }
                childIndex = parentIndex;
                newMaximum = newParentMaximum;
            }
        }
        return leafIndex;
    } catch (const std::exception&) {
        return -1;
    }
}

int InsertNewRecordAtIndex(string filename, int Key, int ByteOffset) {
    BTree tree(filename);
    return tree.insertRecord(Key, ByteOffset);
}
