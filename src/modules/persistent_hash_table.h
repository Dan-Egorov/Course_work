#pragma once
#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class PersistentHashTable {
private:
    struct Entry {
        std::string key;
        std::string value;
        std::shared_ptr<const Entry> next;

        Entry(std::string key, std::string value, std::shared_ptr<const Entry> next);
    };

    struct Node {
        std::shared_ptr<const Node> left;
        std::shared_ptr<const Node> right;
        std::shared_ptr<const Entry> entries;

        Node(std::shared_ptr<const Node> left = nullptr,
             std::shared_ptr<const Node> right = nullptr,
             std::shared_ptr<const Entry> entries = nullptr);
    };

    using NodePtr = std::shared_ptr<const Node>;
    using EntryPtr = std::shared_ptr<const Entry>;

    NodePtr root;
    std::size_t count;

    std::uint64_t hashKey(std::string key);

    EntryPtr setEntry(EntryPtr head, std::string key, std::string value);
    EntryPtr eraseEntry(EntryPtr head, std::string key, bool& removed);

    NodePtr putNode(NodePtr node, std::uint64_t hash, int depth, std::string key, std::string value);
    NodePtr delNode(NodePtr node, std::uint64_t hash, int depth, std::string key, bool& removed);

    bool getNode(NodePtr node, std::uint64_t hash, int depth, std::string key, std::string& value);

    void collectEntries(NodePtr node, std::vector<std::pair<std::string, std::string>>& result);

public:
    PersistentHashTable();

    PersistentHashTable put(std::string key, std::string value);
    bool get(std::string key, std::string& value);
    PersistentHashTable del(std::string key);

    std::size_t size();
    bool empty();
    std::vector<std::pair<std::string, std::string>> get_all();
};
