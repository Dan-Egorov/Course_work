#include "persistent_hash_table.h"
#include <functional>
#include <utility>

PersistentHashTable::Entry::Entry(std::string key, std::string value, std::shared_ptr<const Entry> next)
: key(key), value(value), next(next) {}

PersistentHashTable::Node::Node(std::shared_ptr<const Node> left, std::shared_ptr<const Node> right,
    std::shared_ptr<const Entry> entries)
    : left(left), right(right), entries(entries) {}

PersistentHashTable::PersistentHashTable() : root(nullptr), count(0) {}

std::uint64_t PersistentHashTable::hashKey(std::string key) {
    return static_cast<std::uint64_t>(std::hash<std::string>{}(key));
}

PersistentHashTable::EntryPtr PersistentHashTable::setEntry(EntryPtr head, std::string key, std::string value) {
    if (!head) {
        return std::make_shared<Entry>(key, value, nullptr);
    }

    if (head->key == key) {
        return std::make_shared<Entry>(key, value, head->next);
    }

    EntryPtr new_next = setEntry(head->next, key, value);
    return std::make_shared<Entry>(head->key, head->value, new_next);
}

PersistentHashTable::EntryPtr PersistentHashTable::eraseEntry(EntryPtr head, std::string key, bool& removed) {
    if (!head) {
        return nullptr;
    }

    if (head->key == key) {
        removed = true;
        return head->next;
    }

    EntryPtr new_next = eraseEntry(head->next, key, removed);

    if (!removed) {
        return head;
    }

    return std::make_shared<Entry>(head->key, head->value, new_next);
}

PersistentHashTable::NodePtr PersistentHashTable::putNode(NodePtr node, std::uint64_t hash, int depth,
    std::string key, std::string value) {
    if (depth == 64) {
        EntryPtr entries = node ? node->entries : nullptr;
        return std::make_shared<Node>(nullptr, nullptr, setEntry(entries, key, value));
    }

    NodePtr left = node ? node->left : nullptr;
    NodePtr right = node ? node->right : nullptr;

    int bit = static_cast<int>((hash >> (63 - depth)) & 1);

    if (bit == 0) {
        left = putNode(left, hash, depth + 1, key, value);
    } else {
        right = putNode(right, hash, depth + 1, key, value);
    }

    return std::make_shared<Node>(left, right, nullptr);
}

PersistentHashTable::NodePtr PersistentHashTable::delNode(NodePtr node, std::uint64_t hash, int depth,
    std::string key, bool& removed) {
    if (!node) {
        return nullptr;
    }

    if (depth == 64) {
        EntryPtr entries = eraseEntry(node->entries, key, removed);

        if (!removed) {
            return node;
        }

        if (!entries) {
            return nullptr;
        }

        return std::make_shared<Node>(nullptr, nullptr, entries);
    }

    NodePtr left = node->left;
    NodePtr right = node->right;

    int bit = static_cast<int>((hash >> (63 - depth)) & 1);

    if (bit == 0) {
        left = delNode(left, hash, depth + 1, key, removed);
    } else {
        right = delNode(right, hash, depth + 1, key, removed);
    }

    if (!removed) {
        return node;
    }

    if (!left && !right) {
        return nullptr;
    }

    return std::make_shared<Node>(left, right, nullptr);
}

bool PersistentHashTable::getNode(NodePtr node, std::uint64_t hash, int depth,
    std::string key, std::string& value) {
    if (!node) {
        return false;
    }

    if (depth == 64) {
        EntryPtr current = node->entries;

        while (current) {
            if (current->key == key) {
                value = current->value;
                return true;
            }

            current = current->next;
        }

        return false;
    }

    int bit = static_cast<int>((hash >> (63 - depth)) & 1);

    if (bit == 0) {
        return getNode(node->left, hash, depth + 1, key, value);
    }

    return getNode(node->right, hash, depth + 1, key, value);
}

PersistentHashTable PersistentHashTable::put(std::string key, std::string value) {
    PersistentHashTable result = *this;

    std::string old_value;
    bool exists = get(key, old_value);

    result.root = putNode(root, hashKey(key), 0, key, value);

    if (!exists) {
        result.count++;
    }

    return result;
}

bool PersistentHashTable::get(std::string key, std::string& value) {
    return getNode(root, hashKey(key), 0, key, value);
}

PersistentHashTable PersistentHashTable::del(std::string key) {
    PersistentHashTable result = *this;
    bool removed = false;

    result.root = delNode(root, hashKey(key), 0, key, removed);

    if (removed) {
        result.count--;
    }

    return result;
}

std::size_t PersistentHashTable::size() {
    return count;
}

bool PersistentHashTable::empty() {
    return count == 0;
}

void PersistentHashTable::collectEntries(NodePtr node, std::vector<std::pair<std::string, std::string>>& result) {
    if (!node) {
        return;
    }

    if (node->entries) {
        EntryPtr current = node->entries;

        while (current) {
            result.emplace_back(current->key, current->value);
            current = current->next;
        }

        return;
    }

    collectEntries(node->left, result);
    collectEntries(node->right, result);
}

std::vector<std::pair<std::string, std::string>> PersistentHashTable::get_all() {
    std::vector<std::pair<std::string, std::string>> result;
    result.reserve(count);

    collectEntries(root, result);

    return result;
}
