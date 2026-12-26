#ifndef BTREE_H
#define BTREE_H

#include "FileManager.h"
#include "Node.h"
#include <string>
#include <vector>
#include <utility>

// Shared key/value entry types. Defined at namespace scope so the declarations
// here and the definitions in Insert.cpp resolve to the exact same type.
using Entry = std::pair<int, int>;
using Entries = std::vector<Entry>;

class BTree {
private:
    FileManager fileManager;
    int rootNodeIndex;

    // Search/insert helpers.
    int findChildPosition(const Node& node, int key);

    // Person 5: overflow handling for leaf and internal nodes.
    bool redistribute(int nodeIndex,
                      std::vector<std::pair<int, int>>& entries,
                      bool nonLeaf, int parentIndex);
    void splitLeafNode(int nodeIndex,
                       const Entries& entries,
                       const std::vector<int>& path);
    void splitNonLeafNode(int nodeIndex,
                          const Entries& entries,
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
