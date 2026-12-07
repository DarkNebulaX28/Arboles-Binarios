#include "TreeCore/Nodes/BinaryNode.hpp"

namespace arboris {

int nodeHeight(const BinaryNode* node) noexcept {
    return (node != nullptr) ? node->height : 0;
}

int balanceFactor(const BinaryNode* node) noexcept {
    if (node == nullptr) {
        return 0;
    }
    return nodeHeight(node->left) - nodeHeight(node->right);
}

void updateHeight(BinaryNode* node) noexcept {
    if (node == nullptr) {
        return;
    }
    const int leftHeight = nodeHeight(node->left);
    const int rightHeight = nodeHeight(node->right);
    node->height = 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
}

bool isNodeBalanced(const BinaryNode* node) noexcept {
    if (node == nullptr) {
        return true;
    }
    const int fe = balanceFactor(node);
    return fe >= -1 && fe <= 1;
}

bool isSubtreeBalanced(const BinaryNode* node) noexcept {
    if (node == nullptr) {
        return true;
    }
    return isNodeBalanced(node) && isSubtreeBalanced(node->left) &&
           isSubtreeBalanced(node->right);
}

std::size_t countSubtreeNodes(const BinaryNode* node) noexcept {
    if (node == nullptr) {
        return 0;
    }
    return 1 + countSubtreeNodes(node->left) + countSubtreeNodes(node->right);
}

void destroySubtree(BinaryNode*& root) noexcept {
    if (root == nullptr) {
        return;
    }
    destroySubtree(root->left);
    destroySubtree(root->right);
    delete root;
    root = nullptr;
}

BinaryNode* cloneSubtree(const BinaryNode* root) {
    if (root == nullptr) {
        return nullptr;
    }
    BinaryNode* copy = new BinaryNode(root->key);
    copy->height = root->height;
    copy->left = cloneSubtree(root->left);
    copy->right = cloneSubtree(root->right);
    return copy;
}

} // namespace arboris
