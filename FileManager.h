#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>
#include <fstream>
#include "Node.h"

class FileManager {
private:
    std::string filename;
    int nodeSize;  // sizeof(Node)
    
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
    
    // Free list operations
    int getFirstFreeNode();
    void updateFreeListHead(int newNodeIndex);
    void addNodeToFreeList(int nodeIndex);
    
    // Utility
    int getTotalNodes();
};

#endif