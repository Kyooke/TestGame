#pragma once

#include <memory>
#include <vector>
#include <functional>
#include <utility>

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

class CompositeNode : public BTNode
{
public:
    void AddChild(std::unique_ptr<BTNode> child)
    {
        if (child != nullptr)
        {
            children_.push_back(std::move(child));
        }
    }

protected:
    std::vector<std::unique_ptr<BTNode>> children_;
};

class SelectorNode : public CompositeNode
{
public:
    NodeStatus Execute() override
    {
        for (auto& child : children_)
        {
            NodeStatus status = child->Execute();
            if (status != NodeStatus::Failure)
            {
                return status;
            }
        }
        return NodeStatus::Failure;
    }
};

class SequenceNode : public CompositeNode
{
public:
    NodeStatus Execute() override
    {
        for (auto& child : children_)
        {
            NodeStatus status = child->Execute();
            if (status != NodeStatus::Success)
            {
                return status;
            }
        }
        return NodeStatus::Success;
    }
};

class ConditionNode : public BTNode
{
public:
    explicit ConditionNode(std::function<bool()> condition)
        : condition_(std::move(condition))
    {
    }

    NodeStatus Execute() override
    {
        if (condition_ && condition_())
        {
            return NodeStatus::Success;
        }
        return NodeStatus::Failure;
    }

private:
    std::function<bool()> condition_;
};

class ActionNode : public BTNode
{
public:
    explicit ActionNode(std::function<NodeStatus()> action)
        : action_(std::move(action))
    {
    }

    NodeStatus Execute() override
    {
        if (!action_)
        {
            return NodeStatus::Failure;
        }
        return action_();
    }

private:
    std::function<NodeStatus()> action_;
};

class BehaviorTree
{
public:
    explicit BehaviorTree(std::unique_ptr<BTNode> root)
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
