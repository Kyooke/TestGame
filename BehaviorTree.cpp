#include "BehaviorTree.h"

BehaviorTree::BehaviorTree(std::unique_ptr<BTNode> root)
    : root_(std::move(root))
{
}

NodeStatus BehaviorTree::Update()
{
    if (root_ == nullptr)
    {
        return NodeStatus::Failure;
    }

    return root_->Execute();
}