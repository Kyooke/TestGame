#pragma once

#include "BTNode.h"
#include <functional>

class ConditionNode : public BTNode
{
public:
    ConditionNode(std::function<bool()> condition);

    NodeStatus Execute() override;

private:
    std::function<bool()> condition_;
};
