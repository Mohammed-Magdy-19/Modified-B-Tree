# Modified B-Tree Index File (C++)

A disk-based **Modified B-Tree** index implementation (order `m = 5`) built in C++14 for File Management Assignment 2.

## Overview

- **Binary File Layout**: Each node is stored as **11 `int` values (44 bytes)**:
  - `values[0]`: Node flag (`-1` = header / free list node, `0` = leaf node, `1` = non-leaf node)
  - `values[1..10]`: 5 `(Key, Value)` pairs:
    - In **leaf nodes**: `(RecordID, ByteOffset)`
    - In **non-leaf nodes**: `(MaxKeyInSubtree, ChildNodeIndex)`
    - Unused slots are padded with `(-1, -1)`
- **Header & Free List**:
  - **Node 0** is the header node; `values[1]` stores the index of the first free node (`-1` when the file is full).
  - **Node 1** is permanently reserved as the root node once the first record is inserted.

## Project Structure & Team Responsibilities

| Member | Responsibility | Files |
| :--- | :--- | :--- |
| **Mohammed Magdy** | Node Structure & Basic Operations | `Node.h` |
| **Mazen Mahmoud** | File Manager (Binary I/O & Free List) | `FileManager.h`, `FileManager.cpp` |
| **Mahmoud Khaled** | Search Function (`SearchARecord`) | `BTree.h`, `BTree.cpp`, `tests/test_search.cpp`, `tests/test_node_fix.cpp` |
| **Adham Mohammed** | Basic Insert Function (`InsertNewRecordAtIndex`) | `Insert.h`, `Insert.cpp`, `tests/test_insert.cpp` |
| **Mamdouh Hafez** | Split & Redistribution (`redistribute`, `splitLeafNode`, `splitNonLeafNode`) | `BTree.h`, `Insert.cpp`, `tests/test_person5.cpp` |
| **Mohammed Abdelmaqsoud** | Display, Main, Integration, Build & Docs | `BTree.h`, `BTree.cpp`, `main.cpp`, `Makefile`, `CMakeLists.txt`, `README.md` |

## Public API

All core operations are exposed both as `BTree` class methods and as assignment free functions in `BTree.h` (and `Insert.h`):

```cpp
void CreateIndexFileFile(std::string filename, int numberOfRecords);
int  InsertNewRecordAtIndex(std::string filename, int Key, int ByteOffset);
int  SearchARecord(std::string filename, int RecordID);
void DisplayIndexFileContent(std::string filename);
```

## Build & Run

```cmd
cd Modified-B-Tree
mingw32-make run
```

To run all unit tests:

```cmd
mingw32-make test
```

## Example `DisplayIndexFileContent()` Output

```text
=====================================================================================
Node  | Flag  | (K0, V0)    | (K1, V1)    | (K2, V2)    | (K3, V3)    | (K4, V4)    
-------------------------------------------------------------------------------------
   0  |   -1  | (-1, -1)    | (-1, -1)    | (-1, -1)    | (-1, -1)    | (-1, -1)    
   1  |    1  | (10, 8)     | (30, 9)     | (-1, -1)    | (-1, -1)    | (-1, -1)    
...
=====================================================================================
```
