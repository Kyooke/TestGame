#include "ActionNode.h"

ActionNode::ActionNode(std::function<NodeStatus()> action)
    : action_(action)
{
}

NodeStatus ActionNode::Execute()
{
    return action_();
}
