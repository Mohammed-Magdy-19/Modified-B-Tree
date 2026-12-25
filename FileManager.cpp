#include "FileManager.h"
#include <stdexcept>

namespace {
const int INTS_PER_NODE = 11;

std::vector<int> makeFreeNodeInts(int nextFreeNode) {
    std::vector<int> values(INTS_PER_NODE, -1);
    values[1] = nextFreeNode;
    return values;
}

std::vector<int> toInts(const Node& node) {
    std::vector<int> values;
    values.push_back(node.getIsNonLeaf() ? 1 : 0);
    for (const auto& pair : node.getData()) {
        values.push_back(pair.first);
        values.push_back(pair.second);
    }
    return values;
}
}

FileManager::FileManager(std::string filename)
    : filename(filename), nodeSize(INTS_PER_NODE * static_cast<int>(sizeof(int))) {}

FileManager::~FileManager() {
    closeFile();
}

void FileManager::ensureOpen() {
    if (!file.is_open()) {
        openFile(std::ios::in | std::ios::out);
    }
}

void FileManager::openFile(std::ios_base::openmode mode) {
    closeFile();
    file.open(filename, mode | std::ios::binary);
    if (!file) {
        throw std::runtime_error("Cannot open file: " + filename);
    }
}

void FileManager::closeFile() {
    if (file.is_open()) {
        file.close();
    }
}

void FileManager::createFile(int numberOfRecords) {
    openFile(std::ios::out | std::ios::trunc);
    for (int i = 0; i < numberOfRecords; ++i) {
        int next = (i + 1 < numberOfRecords) ? i + 1 : -1;
        writeInts(i, makeFreeNodeInts(next));
    }
    closeFile();
}

std::vector<int> FileManager::readInts(int nodeIndex) {
    ensureOpen();
    std::vector<int> values(INTS_PER_NODE);
    file.clear();
    file.seekg(static_cast<std::streamoff>(nodeIndex) * nodeSize);
    file.read(reinterpret_cast<char*>(values.data()), nodeSize);
    if (!file) {
        throw std::runtime_error("Cannot read node " + std::to_string(nodeIndex));
    }
    return values;
}

void FileManager::writeInts(int nodeIndex, const std::vector<int>& values) {
    ensureOpen();
    file.clear();
    file.seekp(static_cast<std::streamoff>(nodeIndex) * nodeSize);
    file.write(reinterpret_cast<const char*>(values.data()), nodeSize);
    file.flush();
    if (!file) {
        throw std::runtime_error("Cannot write node " + std::to_string(nodeIndex));
    }
}

void FileManager::readNode(int nodeIndex, Node& node) {
    std::vector<int> values = readInts(nodeIndex);
    node.clear();
    node.setIsNonLeaf(values[0] == 1);
    for (int i = 0; i < 5; ++i) {
        node.setKey(i, values[1 + 2 * i]);
        node.setValue(i, values[2 + 2 * i]);
    }
}

void FileManager::writeNode(int nodeIndex, const Node& node) {
    writeInts(nodeIndex, toInts(node));
}

std::vector<int> FileManager::readRawNode(int nodeIndex) {
    return readInts(nodeIndex);
}

int FileManager::getFirstFreeNode() {
    return readInts(0)[1];
}

void FileManager::updateFreeListHead(int newNodeIndex) {
    writeInts(0, makeFreeNodeInts(newNodeIndex));
}

void FileManager::addNodeToFreeList(int nodeIndex) {
    writeInts(nodeIndex, makeFreeNodeInts(getFirstFreeNode()));
    updateFreeListHead(nodeIndex);
}

int FileManager::getTotalNodes() {
    std::ifstream in(filename, std::ios::binary | std::ios::ate);
    if (!in) {
        return 0;
    }
    return static_cast<int>(in.tellg()) / nodeSize;
}
