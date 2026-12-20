#include <iostream>
#include "../Node.h"

static int passed = 0;
static int failed = 0;

#define CHECK(expr)                                                          \
    do {                                                                     \
        if (expr) {                                                          \
            ++passed;                                                        \
            std::cout << "[PASS] " << #expr << "\n";                         \
        } else {                                                             \
            ++failed;                                                        \
            std::cout << "[FAIL] " << #expr << " (line " << __LINE__ << ")\n"; \
        }                                                                    \
    } while (0)

int main() {
    // 1. Empty node, insertSorted(5, 50)
    {
        Node n;
        n.insertSorted(5, 50);
        CHECK(n.getKey(0) == 5);
        CHECK(n.getValue(0) == 50);
        CHECK(n.getValidCount() == 1);
        CHECK(n.getKey(1) == -1);
    }

    // 2. Insert 10, 3, 7, 14, 24 in that order
    {
        Node n;
        n.insertSorted(10, 100);
        n.insertSorted(3, 30);
        n.insertSorted(7, 70);
        n.insertSorted(14, 140);
        n.insertSorted(24, 240);
        CHECK(n.getKey(0) == 3 && n.getValue(0) == 30);
        CHECK(n.getKey(1) == 7 && n.getValue(1) == 70);
        CHECK(n.getKey(2) == 10 && n.getValue(2) == 100);
        CHECK(n.getKey(3) == 14 && n.getValue(3) == 140);
        CHECK(n.getKey(4) == 24 && n.getValue(4) == 240);
    }

    // 3. On [3, 7, 10, 14, -1]: searchKey checks
    {
        Node n;
        n.insertSorted(3, 12);
        n.insertSorted(7, 24);
        n.insertSorted(10, 48);
        n.insertSorted(14, 72);
        CHECK(n.searchKey(14) == 72);
        CHECK(n.searchKey(11) == -1);
        CHECK(n.searchKey(0) == -1);
        CHECK(n.searchKey(99) == -1);
    }

    // 4. Key 0 is valid
    {
        Node n;
        n.insertSorted(3, 12);
        n.insertSorted(7, 24);
        n.insertSorted(0, 276);
        CHECK(n.getKey(0) == 0);
        CHECK(n.getValue(0) == 276);
        CHECK(n.getKey(1) == 3);
        CHECK(n.getKey(2) == 7);
        CHECK(n.searchKey(0) == 276);
    }

    // 5. Inserting an existing key updates its value without adding a slot
    {
        Node n;
        n.insertSorted(3, 12);
        n.insertSorted(7, 24);
        n.insertSorted(10, 48);
        int countBefore = n.getValidCount();
        n.insertSorted(7, 999);
        CHECK(n.getValidCount() == countBefore);
        CHECK(n.searchKey(7) == 999);
    }

    // 6. removeKey(7) on [3, 7, 10, 14, 24] and removeKey(99)
    {
        Node n;
        n.insertSorted(3, 12);
        n.insertSorted(7, 24);
        n.insertSorted(10, 48);
        n.insertSorted(14, 72);
        n.insertSorted(24, 60);
        CHECK(n.removeKey(7) == true);
        CHECK(n.getKey(0) == 3);
        CHECK(n.getKey(1) == 10);
        CHECK(n.getKey(2) == 14);
        CHECK(n.getKey(3) == 24);
        CHECK(n.getKey(4) == -1);
        CHECK(n.removeKey(99) == false);
    }

    // 7. searchKey(5) on an empty node returns -1
    {
        Node n;
        CHECK(n.searchKey(5) == -1);
    }

    std::cout << "\nSummary: " << passed << " passed, " << failed << " failed.\n";
    return failed == 0 ? 0 : 1;
}
