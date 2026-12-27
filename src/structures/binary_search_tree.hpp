#pragma once
#include <cstddef>
#include <utility>

namespace mazelab {
// 实验编号索引。用指向链接的指针处理根节点和普通节点的替换。
template<class Key, class Value>
class BinarySearchTree {
    struct Node { Key key; Value value; Node* left; Node* right; };
    Node* root_ = nullptr;
    std::size_t size_ = 0;

    Node** locate(const Key& key) {
        auto** link = &root_;
        while (*link) {
            if (key < (*link)->key) link = &(*link)->left;
            else if ((*link)->key < key) link = &(*link)->right;
            else break;
        }
        return link;
    }
public:
    BinarySearchTree() = default;
    BinarySearchTree(const BinarySearchTree&) = delete;
    BinarySearchTree& operator=(const BinarySearchTree&) = delete;
    ~BinarySearchTree() { clear(); }
    std::size_t size() const { return size_; }
    bool empty() const { return !root_; }

    // 重复键返回 false，保留原值。
    bool insert(Key key, Value value) {
        auto** link = locate(key);
        if (*link) return false;
        *link = new Node{std::move(key), std::move(value), nullptr, nullptr};
        ++size_;
        return true;
    }
    const Value* find(const Key& key) const {
        auto* node = root_;
        while (node) {
            if (key < node->key) node = node->left;
            else if (node->key < key) node = node->right;
            else return &node->value;
        }
        return nullptr;
    }
    // 两个孩子都存在时，摘下右子树的最小节点接替被删节点。
    bool erase(const Key& key) {
        auto** link = locate(key);
        auto* node = *link;
        if (!node) return false;
        if (!node->left) *link = node->right;
        else if (!node->right) *link = node->left;
        else {
            auto** next = &node->right;
            while ((*next)->left) next = &(*next)->left;
            auto* successor = *next;
            *next = successor->right;
            successor->left = node->left;
            successor->right = node->right;
            *link = successor;
        }
        delete node;
        --size_;
        return true;
    }
    // 逐次右旋消去左分支，避免顺序插入形成长链时递归析构。
    void clear() {
        while (root_) {
            auto* node = root_;
            if (node->left) {
                root_ = node->left;
                node->left = root_->right;
                root_->right = node;
            } else {
                root_ = node->right;
                delete node;
            }
        }
        size_ = 0;
    }
};
}
