#ifndef BTREE_H
#define BTREE_H

#include "FileManager.h"
#include "Node.h"
#include <string>
#include <vector>
#include <utility>

class BTree {
private:
    FileManager fileManager;
    int rootNodeIndex;

    // Existing search/insert helpers used by the team's current BTree.cpp.
    int findChildPosition(const Node& node, int key);
    void insertIntoLeaf(Node& node, int key, int value);
    void insertSeparator(Node& node, int key, int childIndex);

    // Person 5: overflow handling for leaf and internal nodes.
    bool redistribute(int nodeIndex,
                      std::vector<std::pair<int, int>>& entries,
                      bool nonLeaf, int parentIndex);
    void splitLeafNode(int nodeIndex,
                       const std::vector<std::pair<int, int>>& entries,
                       const std::vector<int>& path);
    void splitNonLeafNode(int nodeIndex,
                          const std::vector<std::pair<int, int>>& entries,
                          const std::vector<int>& parentPath);
    void propagateSplit(int leftIndex, int rightIndex,
                        int leftMaximum, int rightMaximum,
                        const std::vector<int>& parentPath,
                        bool childrenAreNonLeaf);

public:
    BTree(std::string filename);
    void createIndexFile(int numberOfRecords);
    int insertRecord(int key, int byteOffset);
    int searchRecord(int recordID);
    void displayIndexContent();
};

void CreateIndexFileFile(std::string filename, int numberOfRecords);
void CreateIndexFile(std::string filename, int numberOfRecords);
int InsertNewRecordAtIndex(std::string filename, int Key, int ByteOffset);
int SearchARecord(std::string filename, int RecordID);
void DisplayIndexFileContent(std::string filename);

#endif
