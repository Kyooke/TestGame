#pragma once

#include "BTNode.h"
#include <functional>

class ActionNode : public BTNode
{
public:
    ActionNode(std::function<NodeStatus()> action);

    NodeStatus Execute() override;

private:
    std::function<NodeStatus()> action_;
};
