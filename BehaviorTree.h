
#pragma once

#include <memory>
#include <vector>
#include <functional>
#include <utility>

// ========================================
// BTNode
// ========================================

enum class NodeStatus
{
    Success,
    Failure,
    Running
};

class BTNode
{
public:
    virtual ~BTNode() = default;

    virtual NodeStatus Execute() = 0;
};

// ========================================
// CompositeNode
// ========================================

class CompositeNode : public BTNode
{
public:
    void AddChild(std::unique_ptr<BTNode> child)
    {
        children_.push_back(std::move(child));
    }

protected:
    std::vector<std::unique_ptr<BTNode>> children_;
};

// ========================================
// SelectorNode
// ========================================

class SelectorNode : public CompositeNode
{
public:
    NodeStatus Execute() override
    {
        for (auto& child : children_)
        {
            NodeStatus status = child->Execute();

            if (status == NodeStatus::Success)
            {
                return NodeStatus::Success;
            }

            if (status == NodeStatus::Running)
            {
                return NodeStatus::Running;
            }
        }

        return NodeStatus::Failure;
    }
};

// ========================================
// SequenceNode
// ========================================

class SequenceNode : public CompositeNode
{
public:
    NodeStatus Execute() override
    {
        for (auto& child : children_)
        {
            NodeStatus status = child->Execute();

            if (status == NodeStatus::Failure)
            {
                return NodeStatus::Failure;
            }

            if (status == NodeStatus::Running)
            {
                return NodeStatus::Running;
            }
        }

        return NodeStatus::Success;
    }
};

// ========================================
// ConditionNode
// ========================================

class ConditionNode : public BTNode
{
public:
    ConditionNode(std::function<bool()> condition)
        : condition_(condition)
    {
    }

    NodeStatus Execute() override
    {
        if (condition_())
        {
            return NodeStatus::Success;
        }

        return NodeStatus::Failure;
    }

private:
    std::function<bool()> condition_;
};

// ========================================
// ActionNode
// ========================================

class ActionNode : public BTNode
{
public:
    ActionNode(std::function<NodeStatus()> action)
        : action_(action)
    {
    }

    NodeStatus Execute() override
    {
        return action_();
    }

private:
    std::function<NodeStatus()> action_;
};

// ========================================
// BehaviorTree
// ========================================

class BehaviorTree
{
public:
    BehaviorTree(std::unique_ptr<BTNode> root)
        : root_(std::move(root))
    {
    }

    NodeStatus Update()
    {
        if (root_ == nullptr)
        {
            return NodeStatus::Failure;
        }

        return root_->Execute();
    }

private:
    std::unique_ptr<BTNode> root_;
};
