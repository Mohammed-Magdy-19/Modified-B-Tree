#include "../BTree.h"
#include "../FileManager.h"
#include "../Insert.h"
#include "../Node.h"

#include <cstdio>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

static int passed = 0;
static int failed = 0;
#define CHECK(x) do { if (x) { ++passed; } else { ++failed; std::cerr << "[FAIL] " << #x << " line " << __LINE__ << "\n"; } } while (0)

static Node leaf(const std::vector<std::pair<int,int>>& values) {
    Node n;
    n.setIsNonLeaf(false);
    for (size_t i=0; i<values.size() && i<5; ++i) {
        n.setKey(static_cast<int>(i), values[i].first);
        n.setValue(static_cast<int>(i), values[i].second);
    }
    return n;
}
static Node internal(const std::vector<std::pair<int,int>>& values) {
    Node n;
    n.setIsNonLeaf(true);
    for (size_t i=0; i<values.size() && i<5; ++i) {
        n.setKey(static_cast<int>(i), values[i].first);
        n.setValue(static_cast<int>(i), values[i].second);
    }
    return n;
}
static std::vector<std::pair<int,int>> entries(const Node& n) {
    std::vector<std::pair<int,int>> v;
    for(int i=0;i<5 && n.getKey(i)!=-1;++i) v.push_back({n.getKey(i),n.getValue(i)});
    return v;
}

int main() {
    // Case 1: a full root leaf splits into two leaves and a permanent root.
    {
        const std::string f="p5_root_leaf.bin";
        FileManager fm(f); fm.createFile(10);
        CHECK(InsertNewRecordAtIndex(f,10,100)==1);
        CHECK(InsertNewRecordAtIndex(f,20,200)==1);
        CHECK(InsertNewRecordAtIndex(f,30,300)==1);
        CHECK(InsertNewRecordAtIndex(f,40,400)==1);
        CHECK(InsertNewRecordAtIndex(f,50,500)==1);
        CHECK(InsertNewRecordAtIndex(f,60,600)>1);
        Node root; fm.readNode(1,root);
        CHECK(root.isNonLeaf());
        CHECK(root.getValidCount()==2);
        BTree tree(f);
        for(int k=10;k<=60;k+=10) CHECK(tree.searchRecord(k)==k*10);
        std::remove(f.c_str());
    }

    // Case 2: redistribution to the left sibling (the assignment's page-4 pattern).
    {
        const std::string f="p5_redistribution.bin";
        FileManager fm(f); fm.createFile(10);
        fm.writeNode(1, internal({{3,2},{10,3},{30,4}}));
        fm.writeNode(2, leaf({{1,10},{2,20},{3,30}}));
        fm.writeNode(3, leaf({{5,50},{7,70},{8,80},{9,90},{10,100}}));
        fm.writeNode(4, leaf({{14,140},{15,150},{19,190},{24,240},{30,300}}));
        fm.updateFreeListHead(5);
        CHECK(InsertNewRecordAtIndex(f,6,60)==3);
        Node left, middle, parent;
        fm.readNode(2,left); fm.readNode(3,middle); fm.readNode(1,parent);
        CHECK((entries(left)==std::vector<std::pair<int,int>>({{1,10},{2,20},{3,30},{5,50}})));
        CHECK((entries(middle)==std::vector<std::pair<int,int>>({{6,60},{7,70},{8,80},{9,90},{10,100}})));
        CHECK(parent.getKey(0)==5 && parent.getKey(1)==10);
        BTree tree(f);
        CHECK(tree.searchRecord(6)==60);
        std::remove(f.c_str());
    }

    // Case 3: full assignment sequence, including leaf split, internal split,
    // cascading split, and creation of a new root level.
    {
        const std::string f="p5_cascading.bin";
        FileManager fm(f); fm.createFile(10);
        const int values[][2] = {
            {3,12},{7,24},{10,48},{24,60},{14,72},{19,84},
            {30,96},{15,108},{1,120},{5,132},{2,144},{8,156},
            {9,168},{6,180},{4,192},{11,204},{12,216},{13,228},
            {17,240},{18,252},{16,264},{0,276}
        };
        for (const auto& item : values)
            CHECK(InsertNewRecordAtIndex(f,item[0],item[1])>0);
        BTree tree(f);
        for (const auto& item : values)
            CHECK(tree.searchRecord(item[0])==item[1]);

        Node root, leftInternal, rightInternal;
        fm.readNode(1,root);
        CHECK(root.isNonLeaf() && root.getValidCount()==2);
        fm.readNode(root.getValue(0),leftInternal);
        fm.readNode(root.getValue(1),rightInternal);
        CHECK(leftInternal.isNonLeaf());
        CHECK(rightInternal.isNonLeaf());
        CHECK(fm.getFirstFreeNode()==-1);
        std::remove(f.c_str());
    }

    std::cout << "Person 5 tests: " << passed << " passed, "
              << failed << " failed\n";
    return failed==0 ? 0 : 1;
}
