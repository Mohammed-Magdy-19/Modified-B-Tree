// ===== [BUGFIX-P3] Changes made by Person 3 (please review) =====
// Bug: std::lower_bound lambdas compared a.first < b.first, but the 5-slot array
//      is padded with trailing -1 keys, so it was not sorted for lower_bound.
// Fix: lambdas now treat key == -1 (empty slot) as INT_MAX.
// Touched: insertSorted(), removeKey(), searchKey(), + #include <climits>
// Test: tests/test_node_fix.cpp
// ================================================================

#ifndef NODE_H
#define NODE_H

#include <vector>
#include <algorithm>
#include <iostream>
#include <utility>
#include <climits>  // [BUGFIX-P3] needed for INT_MAX sentinel in lower_bound lambdas

class Node {
private:
    std::vector<std::pair<int, int>> data;  // 5 pairs: (Key, Value)
    bool is_non_leaf;                        // false = Leaf, true = Non-leaf

public:
    // Constructor: initialize with 5 pairs, all (-1, -1)
    Node() : data(5, {-1, -1}), is_non_leaf(false) {}
    
    // Constructor with specific is_non_leaf value
    explicit Node(bool non_leaf) : data(5, {-1, -1}), is_non_leaf(non_leaf) {}
    
    // Copy constructor
    Node(const Node& other) : data(other.data), is_non_leaf(other.is_non_leaf) {}
    
    // Destructor
    ~Node() = default;
    
    // Assignment operator
    Node& operator=(const Node& other) {
        if (this != &other) {
            data = other.data;
            is_non_leaf = other.is_non_leaf;
        }
        return *this;
    }
    
    // Equality operator
    bool operator==(const Node& other) const {
        return data == other.data && is_non_leaf == other.is_non_leaf;
    }
    
    // Inequality operator
    bool operator!=(const Node& other) const {
        return !(*this == other);
    }
    
    // Less than operator (compare by first key)
    bool operator<(const Node& other) const {
        return getKey(0) < other.getKey(0);
    }
    
    // Stream output operator
    friend std::ostream& operator<<(std::ostream& os, const Node& node) {
        os << (node.is_non_leaf ? "Non-Leaf" : "Leaf") << " Node: [";
        for (size_t i = 0; i < node.data.size(); ++i) {
            os << "(" << node.data[i].first << "," << node.data[i].second << ")";
            if (i < node.data.size() - 1) os << ", ";
        }
        os << "]";
        return os;
    }
    
    // Access operators
    std::pair<int, int>& operator[](int index) {
        return data[index];
    }
    
    const std::pair<int, int>& operator[](int index) const {
        return data[index];
    }
    
    // Getters and Setters
    bool getIsNonLeaf() const { return is_non_leaf; }
    void setIsNonLeaf(bool non_leaf) { is_non_leaf = non_leaf; }
    
    bool isLeaf() const { return !is_non_leaf; }
    bool isNonLeaf() const { return is_non_leaf; }
    
    int getKey(int index) const {
        return (index >= 0 && index < 5) ? data[index].first : -1;
    }
    
    void setKey(int index, int key) {
        if (index >= 0 && index < 5) {
            data[index].first = key;
        }
    }
    
    int getValue(int index) const {
        return (index >= 0 && index < 5) ? data[index].second : -1;
    }
    
    void setValue(int index, int value) {
        if (index >= 0 && index < 5) {
            data[index].second = value;
        }
    }
    
    // Check if node is full (all 5 pairs have valid keys)
    bool isFull() const {
        for (const auto& pair : data) {
            if (pair.first == -1) return false;
        }
        return true;
    }
    
    // Check if node is empty (all pairs are (-1, -1))
    bool isEmpty() const {
        for (const auto& pair : data) {
            if (pair.first != -1) return false;
        }
        return true;
    }
    
    // Get number of valid pairs
    int getValidCount() const {
        int count = 0;
        for (const auto& pair : data) {
            if (pair.first != -1) count++;
        }
        return count;
    }
    
    // Insert key-value pair in sorted order using lower_bound
    void insertSorted(int key, int value) {
        // 1. Find insertion position using lower_bound
        auto it = std::lower_bound(data.begin(), data.end(), 
            std::make_pair(key, value),
            // [BUGFIX-P3] empty slots (-1) must sort AFTER all real keys
            [](const std::pair<int, int>& a, const std::pair<int, int>& b) {
                int ka = (a.first == -1) ? INT_MAX : a.first;
                int kb = (b.first == -1) ? INT_MAX : b.first;
                return ka < kb;
            });
        
        // 2. If we found the exact key, just update the value
        if (it != data.end() && it->first == key) {
            it->second = value;
            return;
        }
        
        // 3. Insert the new pair at the correct position
        // Note: This temporarily makes the vector size 6!
        data.insert(it, std::make_pair(key, value));
        
        // 4. Maintain fixed size of 5 by removing the last element
        // (This removes the trailing {-1, -1} or the overflow element)
        if (data.size() > 5) {
            data.pop_back(); 
        }
    }
    
    bool removeKey(int key) {
        // 1. Find the key using lower_bound
        auto it = std::lower_bound(data.begin(), data.end(), 
            std::make_pair(key, 0),
            // [BUGFIX-P3] empty slots (-1) must sort AFTER all real keys
            [](const std::pair<int, int>& a, const std::pair<int, int>& b) {
                int ka = (a.first == -1) ? INT_MAX : a.first;
                int kb = (b.first == -1) ? INT_MAX : b.first;
                return ka < kb;
            });
        
        // 2. If key is found, erase it
        // Note: This temporarily makes the vector size 4!
        if (it != data.end() && it->first == key) {
            data.erase(it);
            
            // 3. Maintain fixed size of 5 by adding an empty pair at the end
            data.push_back({-1, -1});
            return true;
        }
        
        return false; // Key not found
    }
    
    // Search for a key
    int searchKey(int key) const {
        auto it = std::lower_bound(data.begin(), data.end(), 
            std::make_pair(key, 0),
            // [BUGFIX-P3] empty slots (-1) must sort AFTER all real keys
            [](const std::pair<int, int>& a, const std::pair<int, int>& b) {
                int ka = (a.first == -1) ? INT_MAX : a.first;
                int kb = (b.first == -1) ? INT_MAX : b.first;
                return ka < kb;
            });
        
        if (it != data.end() && it->first == key) {
            return it->second;  // Return value (ByteOffset or ChildIndex)
        }
        return -1;  // Not found
    }
    
    // Get underlying vector
    std::vector<std::pair<int, int>>& getData() { return data; }
    const std::vector<std::pair<int, int>>& getData() const { return data; }
    
    // Clear all data
    void clear() {
        std::fill(data.begin(), data.end(), std::make_pair(-1, -1));
        is_non_leaf = false;
    }
};

#endif // NODE_H