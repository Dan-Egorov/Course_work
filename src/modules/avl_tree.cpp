#include "avl_tree.h"

PersistentAVLTree::Node::Node(std::string key, std::string value, NodePtr left, NodePtr right)
    : key(key), value(value), left(left), right(right) {
    int left_height = 0;
    int right_height = 0;

    if (left != nullptr) left_height = left->height;
    if (right != nullptr) right_height = right->height;

    height = 1 + std::max(left_height, right_height);
}

PersistentAVLTree::PersistentAVLTree(): root(nullptr) {}

bool PersistentAVLTree::get(std::string key, std::string& value) {
    NodePtr curr = root;

    while (curr != nullptr) {
        if (curr->key == key) {
            value = curr->value;
            return true;
        }

        if (curr->key < key) curr = curr->right;
        else curr = curr->left;
    }

    return false;
}

PersistentAVLTree::NodePtr PersistentAVLTree::insert(NodePtr node, std::string key, std::string value) {
    if (node == nullptr) return std::make_shared<const Node>(key, value, nullptr, nullptr);

    if (key < node->key) {
        NodePtr new_left = insert(node->left, key, value);
        NodePtr new_node = std::make_shared<const Node>(node->key, node->value, new_left, node->right);
        return rebalance(new_node);
    }

    if (key > node->key) {
        NodePtr new_right = insert(node->right, key, value);
        NodePtr new_node = std::make_shared<const Node>(node->key, node->value, node->left, new_right);
        return rebalance(new_node);
    }

    return std::make_shared<const Node>(node->key, value, node->left, node->right);
}

PersistentAVLTree PersistentAVLTree::put(std::string key, std::string value) {
    PersistentAVLTree new_tree;
    new_tree.root = insert(root, key, value);
    return new_tree;
}

int PersistentAVLTree::get_balance(NodePtr node) {
    if (node == nullptr) return 0;

    int left_height = 0;
    int right_height = 0;

    if (node->left != nullptr) left_height = node->left->height;
    if (node->right != nullptr) right_height = node->right->height;

    return left_height - right_height;
}

PersistentAVLTree::NodePtr PersistentAVLTree::rotate_right(NodePtr node) {
    if (node == nullptr || node->left == nullptr) return node;

    NodePtr x = node->left;
    NodePtr b = x->right;
    NodePtr new_y = std::make_shared<const Node>(node->key, node->value, b, node->right);
    NodePtr new_root = std::make_shared<const Node>(x->key, x->value, x->left, new_y);

    return new_root;
}

PersistentAVLTree::NodePtr PersistentAVLTree::rotate_left(NodePtr node) {
    if (node == nullptr || node->right == nullptr) return node;

    NodePtr y = node->right;
    NodePtr b = y->left;
    NodePtr new_x = std::make_shared<const Node>(node->key, node->value, node->left, b);
    NodePtr new_root = std::make_shared<const Node>(y->key, y->value, new_x, y->right);

    return new_root;
}

PersistentAVLTree::NodePtr PersistentAVLTree::rebalance(NodePtr node) {
    if (node == nullptr) return node;

    int balance = get_balance(node);

    if (balance > 1) {
        if (get_balance(node->left) >= 0) return rotate_right(node);

        NodePtr new_left = rotate_left(node->left);
        NodePtr new_node = std::make_shared<const Node>(node->key, node->value, new_left, node->right);
        return rotate_right(new_node);
    }

    if (balance < -1) {
        if (get_balance(node->right) <= 0) return rotate_left(node);

        NodePtr new_right = rotate_right(node->right);
        NodePtr new_node = std::make_shared<const Node>(node->key, node->value, node->left, new_right);
        return rotate_left(new_node);
    }

    return node;
}

PersistentAVLTree::NodePtr PersistentAVLTree::findmin(NodePtr node) {
    NodePtr curr = node;

    while (curr->left != nullptr) {
        curr = curr->left;
    }

    return curr;
}

PersistentAVLTree::NodePtr PersistentAVLTree::remove_min(NodePtr node) {
    if (node->left == nullptr) return node->right;

    NodePtr new_left = remove_min(node->left);
    NodePtr new_node = std::make_shared<const Node>(node->key, node->value, new_left, node->right);

    return rebalance(new_node);
}

PersistentAVLTree::NodePtr PersistentAVLTree::erase(NodePtr node, std::string key) {
    if (node == nullptr) return nullptr;

    if (key < node->key) {
        NodePtr new_left = erase(node->left, key);
        if (new_left == node->left) return node;

        NodePtr new_node = std::make_shared<const Node>(node->key, node->value, new_left, node->right);
        return rebalance(new_node);
    }

    if (key > node->key) {
        NodePtr new_right = erase(node->right, key);
        if (new_right == node->right) return node;

        NodePtr new_node = std::make_shared<const Node>(node->key, node->value, node->left, new_right);
        return rebalance(new_node);
    }

    if (node->left == nullptr) return node->right;
    if (node->right == nullptr) return node->left;

    NodePtr successor = findmin(node->right);
    NodePtr new_right = remove_min(node->right);
    NodePtr new_node = std::make_shared<const Node>(successor->key, successor->value, node->left, new_right);

    return rebalance(new_node);
}

PersistentAVLTree PersistentAVLTree::del(std::string key) {
    PersistentAVLTree new_tree;
    new_tree.root = erase(root, key);
    return new_tree;
}

std::vector<std::pair<std::string, std::string>> PersistentAVLTree::get_all() {
    std::vector<std::pair<std::string, std::string>> result;
    std::vector<NodePtr> stack;
    NodePtr curr = root;

    while (curr != nullptr || !stack.empty()) {
        while (curr != nullptr) {
            stack.push_back(curr);
            curr = curr->left;
        }

        curr = stack.back();
        stack.pop_back();
        result.push_back({curr->key, curr->value});
        curr = curr->right;
    }

    return result;
}

std::vector<DiffEntry> PersistentAVLTree::diff(PersistentAVLTree other) {
    std::vector<std::pair<std::string, std::string>> a = get_all();
    std::vector<std::pair<std::string, std::string>> b = other.get_all();
    std::vector<DiffEntry> result;

    std::size_t i = 0;
    std::size_t j = 0;

    while (i < a.size() && j < b.size()) {
        if (a[i].first == b[j].first) {
            if (a[i].second != b[j].second) {
                result.push_back({"MOD", a[i].first, a[i].second, b[j].second});
            }
            i++;
            j++;
        }
        else if (a[i].first < b[j].first) {
            result.push_back({"DEL", a[i].first, a[i].second, ""});
            i++;
        }
        else {
            result.push_back({"ADD", b[j].first, "", b[j].second});
            j++;
        }
    }

    while (i < a.size()) {
        result.push_back({"DEL", a[i].first, a[i].second, ""});
        i++;
    }
    while (j < b.size()) {
        result.push_back({"ADD", b[j].first, "", b[j].second});
        j++;
    }
    return result;
}

void PersistentAVLTree::print_child() {
    if (root == nullptr) return;
    std::vector<NodePtr> children;
    children.push_back(root);

    while (!children.empty()) {
        NodePtr curr = children.front();
        children.erase(children.begin());

        std::cout << curr->key << ": ";

        if (curr->left != nullptr) {
            children.push_back(curr->left);
            std::cout << curr->left->key << "l ";
        }
        if (curr->right != nullptr) {
            children.push_back(curr->right);
            std::cout << curr->right->key << "r ";
        }
        std::cout << std::endl;
    }
    std::cout << "------------" << std::endl;
}