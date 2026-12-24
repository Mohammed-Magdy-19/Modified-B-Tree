#include "Insert.h"
#include "BTree.h"
#include "FileManager.h"
#include "Node.h"

#include <algorithm>
#include <exception>
#include <stdexcept>
#include <utility>
#include <vector>

using Entry = std::pair<int, int>;
using Entries = std::vector<Entry>;

namespace {
const int ROOT_INDEX = 1;
const int CAPACITY = 5;

Entries readEntries(const Node& node) {
    Entries result;
    for (int i = 0; i < CAPACITY; ++i) {
        if (node.getKey(i) == -1) break;
        result.push_back({node.getKey(i), node.getValue(i)});
    }
    return result;
}

void writeEntries(Node& node, const Entries& entries, bool nonLeaf) {
    node.clear();
    node.setIsNonLeaf(nonLeaf);
    for (size_t i = 0; i < entries.size() && i < CAPACITY; ++i) {
        node.setKey(static_cast<int>(i), entries[i].first);
        node.setValue(static_cast<int>(i), entries[i].second);
    }
}

int maxKey(const Entries& entries) {
    return entries.empty() ? -1 : entries.back().first;
}

int findChildSlot(const Entries& parent, int childIndex) {
    for (size_t i = 0; i < parent.size(); ++i)
        if (parent[i].second == childIndex) return static_cast<int>(i);
    return -1;
}

int childPosition(const Entries& entries, int key) {
    for (size_t i = 0; i < entries.size(); ++i)
        if (key <= entries[i].first) return static_cast<int>(i);
    return entries.empty() ? -1 : static_cast<int>(entries.size()) - 1;
}

int allocateNode(FileManager& fm) {
    const int index = fm.getFirstFreeNode();
    if (index <= 0 || index >= fm.getTotalNodes()) return -1;
    Node freeNode;
    fm.readNode(index, freeNode);
    fm.updateFreeListHead(freeNode.getKey(0));
    return index;
}

bool containsKey(FileManager& fm, int key) {
    const int total = fm.getTotalNodes();
    int current = ROOT_INDEX;
    for (int steps = 0; steps < total; ++steps) {
        if (current <= 0 || current >= total) return false;
        Node node;
        fm.readNode(current, node);
        Entries entries = readEntries(node);
        if (node.isLeaf()) {
            for (const Entry& e : entries) if (e.first == key) return true;
            return false;
        }
        const int pos = childPosition(entries, key);
        if (pos < 0) return false;
        current = entries[static_cast<size_t>(pos)].second;
    }
    return false;
}

int findLeafContaining(FileManager& fm, int key) {
    const int total = fm.getTotalNodes();
    int current = ROOT_INDEX;
    for (int steps = 0; steps < total; ++steps) {
        if (current <= 0 || current >= total) return -1;
        Node node;
        fm.readNode(current, node);
        Entries entries = readEntries(node);
        if (node.isLeaf()) {
            for (const Entry& e : entries) if (e.first == key) return current;
            return -1;
        }
        const int pos = childPosition(entries, key);
        if (pos < 0) return -1;
        current = entries[static_cast<size_t>(pos)].second;
    }
    return -1;
}

void refreshAncestors(FileManager& fm, const std::vector<int>& path) {
    for (int level = static_cast<int>(path.size()) - 2; level >= 0; --level) {
        Node child, parent;
        fm.readNode(path[static_cast<size_t>(level + 1)], child);
        fm.readNode(path[static_cast<size_t>(level)], parent);
        Entries childEntries = readEntries(child);
        Entries parentEntries = readEntries(parent);
        const int slot = findChildSlot(parentEntries, path[static_cast<size_t>(level + 1)]);
        if (slot < 0) throw std::runtime_error("Child pointer missing in parent");
        parentEntries[static_cast<size_t>(slot)].first = maxKey(childEntries);
        writeEntries(parent, parentEntries, true);
        fm.writeNode(path[static_cast<size_t>(level)], parent);
    }
}

} // namespace

// Person 5: redistribute entries between a full node and an adjacent sibling.
// The parent stores (maximum key, child index), so both parent entries are refreshed.
bool BTree::redistribute(int nodeIndex, std::vector<std::pair<int, int>>& entries,
                         bool nonLeaf, int parentIndex) {
    Node parentNode;
    fileManager.readNode(parentIndex, parentNode);
    Entries parent = readEntries(parentNode);
    const int slot = findChildSlot(parent, nodeIndex);
    if (slot < 0) return false;

    for (int direction : {-1, 1}) { // prefer the left sibling, as in the assignment example
        const int siblingSlot = slot + direction;
        if (siblingSlot < 0 || siblingSlot >= static_cast<int>(parent.size())) continue;

        const int siblingIndex = parent[static_cast<size_t>(siblingSlot)].second;
        Node siblingNode;
        fileManager.readNode(siblingIndex, siblingNode);
        if (siblingNode.isNonLeaf() != nonLeaf) continue;
        Entries sibling = readEntries(siblingNode);
        if (sibling.size() >= CAPACITY) continue;

        Entries combined;
        if (direction < 0) {
            combined = sibling;
            combined.insert(combined.end(), entries.begin(), entries.end());
        } else {
            combined = entries;
            combined.insert(combined.end(), sibling.begin(), sibling.end());
        }
        std::sort(combined.begin(), combined.end(),
                  [](const Entry& a, const Entry& b) { return a.first < b.first; });
        if (combined.size() > 2 * CAPACITY) continue;

        size_t firstCount = combined.size() / 2;
        if (firstCount > CAPACITY) firstCount = CAPACITY;
        if (combined.size() - firstCount > CAPACITY)
            firstCount = combined.size() - CAPACITY;

        Entries first(combined.begin(), combined.begin() + static_cast<long>(firstCount));
        Entries second(combined.begin() + static_cast<long>(firstCount), combined.end());
        Node firstNode, secondNode;

        if (direction < 0) {
            writeEntries(firstNode, first, nonLeaf);
            writeEntries(secondNode, second, nonLeaf);
            fileManager.writeNode(siblingIndex, firstNode);
            fileManager.writeNode(nodeIndex, secondNode);
            parent[static_cast<size_t>(siblingSlot)].first = maxKey(first);
            parent[static_cast<size_t>(slot)].first = maxKey(second);
        } else {
            writeEntries(firstNode, first, nonLeaf);
            writeEntries(secondNode, second, nonLeaf);
            fileManager.writeNode(nodeIndex, firstNode);
            fileManager.writeNode(siblingIndex, secondNode);
            parent[static_cast<size_t>(slot)].first = maxKey(first);
            parent[static_cast<size_t>(siblingSlot)].first = maxKey(second);
        }
        writeEntries(parentNode, parent, true);
        fileManager.writeNode(parentIndex, parentNode);
        return true;
    }
    return false;
}

// Person 5: split a leaf node after sorting all six key/offset pairs.
void BTree::splitLeafNode(int nodeIndex, const Entries& entries,
                          const std::vector<int>& path) {
    const size_t middle = entries.size() / 2;
    Entries left(entries.begin(), entries.begin() + static_cast<long>(middle));
    Entries right(entries.begin() + static_cast<long>(middle), entries.end());

    if (nodeIndex == ROOT_INDEX) {
        const int leftIndex = allocateNode(fileManager);
        const int rightIndex = allocateNode(fileManager);
        if (leftIndex < 0 || rightIndex < 0)
            throw std::runtime_error("Not enough free nodes for root leaf split");

        Node leftNode, rightNode, rootNode;
        writeEntries(leftNode, left, false);
        writeEntries(rightNode, right, false);
        fileManager.writeNode(leftIndex, leftNode);
        fileManager.writeNode(rightIndex, rightNode);
        writeEntries(rootNode, {{maxKey(left), leftIndex}, {maxKey(right), rightIndex}}, true);
        fileManager.writeNode(ROOT_INDEX, rootNode);
        return;
    }

    const int rightIndex = allocateNode(fileManager);
    if (rightIndex < 0) throw std::runtime_error("No free node for leaf split");

    Node leftNode, rightNode;
    writeEntries(leftNode, left, false);
    writeEntries(rightNode, right, false);
    fileManager.writeNode(nodeIndex, leftNode);
    fileManager.writeNode(rightIndex, rightNode);

    std::vector<int> parentPath(path.begin(), path.end() - 1);
    propagateSplit(nodeIndex, rightIndex, maxKey(left), maxKey(right), parentPath, false);
}

// Person 5: split an overflowing internal node and recursively propagate its median boundary.
void BTree::splitNonLeafNode(int nodeIndex, const Entries& entries,
                             const std::vector<int>& parentPath) {
    const size_t middle = entries.size() / 2;
    Entries left(entries.begin(), entries.begin() + static_cast<long>(middle));
    Entries right(entries.begin() + static_cast<long>(middle), entries.end());

    if (nodeIndex == ROOT_INDEX) {
        const int leftIndex = allocateNode(fileManager);
        const int rightIndex = allocateNode(fileManager);
        if (leftIndex < 0 || rightIndex < 0)
            throw std::runtime_error("Not enough free nodes for root internal split");

        Node leftNode, rightNode, rootNode;
        writeEntries(leftNode, left, true);
        writeEntries(rightNode, right, true);
        fileManager.writeNode(leftIndex, leftNode);
        fileManager.writeNode(rightIndex, rightNode);
        writeEntries(rootNode, {{maxKey(left), leftIndex}, {maxKey(right), rightIndex}}, true);
        fileManager.writeNode(ROOT_INDEX, rootNode);
        return;
    }

    const int rightIndex = allocateNode(fileManager);
    if (rightIndex < 0) throw std::runtime_error("No free node for internal split");

    Node leftNode, rightNode;
    writeEntries(leftNode, left, true);
    writeEntries(rightNode, right, true);
    fileManager.writeNode(nodeIndex, leftNode);
    fileManager.writeNode(rightIndex, rightNode);

    propagateSplit(nodeIndex, rightIndex, maxKey(left), maxKey(right),
                   parentPath, true);
}

// Insert the new right child into the parent. If the parent overflows, split it recursively.
void BTree::propagateSplit(int leftIndex, int rightIndex,
                           int leftMaximum, int rightMaximum,
                           const std::vector<int>& parentPath,
                           bool childrenAreNonLeaf) {
    if (parentPath.empty()) {
        // The root itself split. Keep root index 1 and reuse rightIndex.
        const int newLeftIndex = allocateNode(fileManager);
        if (newLeftIndex < 0) throw std::runtime_error("No free node for new root level");

        Node oldRoot;
        fileManager.readNode(ROOT_INDEX, oldRoot);
        Node leftChild;
        writeEntries(leftChild, readEntries(oldRoot), childrenAreNonLeaf);
        fileManager.writeNode(newLeftIndex, leftChild);

        Node newRoot;
        writeEntries(newRoot, {{leftMaximum, newLeftIndex},
                               {rightMaximum, rightIndex}}, true);
        fileManager.writeNode(ROOT_INDEX, newRoot);
        return;
    }

    const int parentIndex = parentPath.back();
    std::vector<int> grandParentPath(parentPath.begin(), parentPath.end() - 1);
    Node parentNode;
    fileManager.readNode(parentIndex, parentNode);
    Entries parent = readEntries(parentNode);
    const int leftSlot = findChildSlot(parent, leftIndex);
    if (leftSlot < 0) throw std::runtime_error("Split child missing from parent");

    parent[static_cast<size_t>(leftSlot)].first = leftMaximum;
    parent.insert(parent.begin() + leftSlot + 1, {rightMaximum, rightIndex});

    if (parent.size() <= CAPACITY) {
        writeEntries(parentNode, parent, true);
        fileManager.writeNode(parentIndex, parentNode);
        std::vector<int> path = grandParentPath;
        path.push_back(parentIndex);
        refreshAncestors(fileManager, path);
        return;
    }

    if (!grandParentPath.empty() &&
        redistribute(parentIndex, parent, true, grandParentPath.back())) {
        std::vector<int> path = grandParentPath;
        path.push_back(parentIndex);
        refreshAncestors(fileManager, path);
        return;
    }

    splitNonLeafNode(parentIndex, parent, grandParentPath);
}

int BTree::insertRecord(int key, int byteOffset) {
    if (key < 0 || byteOffset < 0) return -1;
    try {
        const int totalNodes = fileManager.getTotalNodes();
        if (totalNodes <= ROOT_INDEX) return -1;

        // On the first insertion, remove the permanent root slot from the free list.
        if (fileManager.getFirstFreeNode() == ROOT_INDEX) {
            Node freeRoot;
            fileManager.readNode(ROOT_INDEX, freeRoot);
            fileManager.updateFreeListHead(freeRoot.getKey(0));
            Node emptyRoot;
            writeEntries(emptyRoot, {}, false);
            fileManager.writeNode(ROOT_INDEX, emptyRoot);
        }

        if (containsKey(fileManager, key)) return -1;

        std::vector<int> path;
        int currentIndex = ROOT_INDEX;
        bool reachedLeaf = false;
        for (int step = 0; step < totalNodes; ++step) {
            if (currentIndex <= 0 || currentIndex >= totalNodes) return -1;
            Node current;
            fileManager.readNode(currentIndex, current);
            path.push_back(currentIndex);
            if (current.isLeaf()) {
                reachedLeaf = true;
                break;
            }
            Entries entries = readEntries(current);
            const int pos = childPosition(entries, key);
            if (pos < 0) return -1;
            currentIndex = entries[static_cast<size_t>(pos)].second;
        }
        if (!reachedLeaf || path.empty()) return -1;

        const int leafIndex = path.back();
        Node leafNode;
        fileManager.readNode(leafIndex, leafNode);
        Entries entries = readEntries(leafNode);
        entries.push_back({key, byteOffset});
        std::sort(entries.begin(), entries.end(),
                  [](const Entry& a, const Entry& b) { return a.first < b.first; });

        if (entries.size() <= CAPACITY) {
            writeEntries(leafNode, entries, false);
            fileManager.writeNode(leafIndex, leafNode);
            refreshAncestors(fileManager, path);
            return leafIndex;
        }

        // Attempt redistribution before allocating a new leaf.
        if (path.size() >= 2 &&
            redistribute(leafIndex, entries, false, path[path.size() - 2])) {
            refreshAncestors(fileManager, path);
            return findLeafContaining(fileManager, key);
        }

        splitLeafNode(leafIndex, entries, path);
        return findLeafContaining(fileManager, key);
    } catch (const std::exception&) {
        return -1;
    }
}

int InsertNewRecordAtIndex(std::string filename, int Key, int ByteOffset) {
    BTree tree(filename);
    return tree.insertRecord(Key, ByteOffset);
}
