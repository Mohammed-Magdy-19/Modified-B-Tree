#ifndef BTREE_H
#define BTREE_H

#include "FileManager.h"
#include "Node.h"
#include <vector>

class BTree {
private:
    FileManager fileManager;
    int rootNodeIndex;
    
    // Helper methods
    int findChildPosition(const Node& node, int key);
    void insertIntoLeaf(Node& node, int key, int value);
    void insertSeparator(Node& node, int key, int childIndex);
    void splitLeafNode(int nodeIndex, int key, int value, std::vector<int>& path);
    void splitNonLeafNode(int nodeIndex, int key, int childIndex, std::vector<int>& path);
    void redistribute(int nodeIndex, int siblingIndex, int parentIndex, int key, int value);
    
public:
    BTree(std::string filename);
    
    // Main operations
    void createIndexFile(int numberOfRecords);
    int insertRecord(int key, int byteOffset);
    int searchRecord(int recordID);
    void displayIndexContent();
};

#endif