
#include "ConditionNode.h"

ConditionNode::ConditionNode(std::function<bool()> condition)
    : condition_(condition)
{
}

NodeStatus ConditionNode::Execute()
{
    if (condition_())
    {
        return NodeStatus::Success;
    }

    return NodeStatus::Failure;
}
