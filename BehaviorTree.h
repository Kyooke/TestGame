#pragma once

#include <memory>
#include <vector>
#include <functional>
#include <utility>

// ノードの実行結果
enum class NodeStatus
{
    Success,    // 成功
    Failure,    // 失敗
    Running     // 実行中
};

// すべてのノードの基底クラス
class BTNode
{
public:
    virtual ~BTNode() = default;

    virtual NodeStatus Execute() = 0;
};

// 複数の子ノードを管理するクラス
class CompositeNode : public BTNode
{
public:
    // 有効な子ノードのみ追加する
    void AddChild(std::unique_ptr<BTNode> child)
    {
        if (child != nullptr)
        {
            children_.push_back(std::move(child));
        }
    }

protected:
    // 子ノードの所有権を管理する
    std::vector<std::unique_ptr<BTNode>> children_;
};

// 子ノードを優先順位順に実行する
// 成功または実行中の場合は後続のノードを実行しない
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

        // すべての子ノードが失敗した場合
        return NodeStatus::Failure;
    }
};

// 子ノードを順番に実行する
// すべての子ノードが成功した場合のみ成功を返す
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

// 外部から設定された条件を判定するノード
class ConditionNode : public BTNode
{
public:
    explicit ConditionNode(std::function<bool()> condition)
        : condition_(std::move(condition))
    {
    }

    NodeStatus Execute() override
    {
        // 条件が設定されており、成立した場合に成功を返す
        if (condition_ && condition_())
        {
            return NodeStatus::Success;
        }

        return NodeStatus::Failure;
    }

private:
    std::function<bool()> condition_;
};

// 外部から設定された行動を実行するノード
class ActionNode : public BTNode
{
public:
    explicit ActionNode(std::function<NodeStatus()> action)
        : action_(std::move(action))
    {
    }

    NodeStatus Execute() override
    {
        // 行動が設定されていない場合は失敗を返す
        if (!action_)
        {
            return NodeStatus::Failure;
        }

        return action_();
    }

private:
    std::function<NodeStatus()> action_;
};

// ビヘイビアツリー全体を管理するクラス
class BehaviorTree
{
public:
    explicit BehaviorTree(std::unique_ptr<BTNode> root)
        : root_(std::move(root))
    {
    }

    // ルートノードからツリーを評価する
    NodeStatus Update()
    {
        if (root_ == nullptr)
        {
            return NodeStatus::Failure;
        }

        return root_->Execute();
    }

private:
    // ルートノードの所有権を管理する
    std::unique_ptr<BTNode> root_;
};