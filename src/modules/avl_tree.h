#pragma once
#include <memory>
#include <iostream>
#include <string>
#include <vector>

struct DiffEntry {
    std::string type;
    std::string key;
    std::string old_value;
    std::string new_value;
};

class PersistentAVLTree {
private:
    struct Node;
    using NodePtr = std::shared_ptr<const Node>;

    struct Node {
        std::string key;
        std::string value;
        NodePtr left;
        NodePtr right;
        int height;

        Node(std::string key, std::string value, NodePtr left, NodePtr right);
    };

    NodePtr root;

    NodePtr rotate_left(NodePtr node);
    NodePtr rotate_right(NodePtr node);
    NodePtr rebalance(NodePtr node);
    NodePtr insert(NodePtr node, std::string key, std::string value);
    int get_balance(NodePtr node);
    NodePtr findmin(NodePtr node);
    NodePtr remove_min(NodePtr node);
    NodePtr erase(NodePtr node, std::string key);
    std::vector<std::pair<std::string, std::string>> get_all();

public:
    PersistentAVLTree();

    bool get(std::string key, std::string& value);
    PersistentAVLTree put(std::string key, std::string value);
    PersistentAVLTree del(std::string key);
    std::vector<DiffEntry> diff(PersistentAVLTree other);
    void print_child();
};