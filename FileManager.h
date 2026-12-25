#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>
#include <fstream>
#include <vector>
#include "Node.h"

class FileManager {
private:
    std::string filename;
    int nodeSize;  // bytes per node: 1 flag + 5 keys + 5 offsets = 11 ints
    std::fstream file;

    void ensureOpen();
    std::vector<int> readInts(int nodeIndex);
    void writeInts(int nodeIndex, const std::vector<int>& values);

public:
    FileManager(std::string filename);
    ~FileManager();

    // File operations
    void createFile(int numberOfRecords);
    void openFile(std::ios_base::openmode mode);
    void closeFile();

    // Node operations
    void readNode(int nodeIndex, Node& node);
    void writeNode(int nodeIndex, const Node& node);
    std::vector<int> readRawNode(int nodeIndex);

    // Free list operations
    int getFirstFreeNode();
    void updateFreeListHead(int newNodeIndex);
    void addNodeToFreeList(int nodeIndex);

    // Utility
    int getTotalNodes();
};

#endif
