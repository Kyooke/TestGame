#pragma once

#include "BTNode.h"
#include <memory>

class BehaviorTree
{
public:
    BehaviorTree(std::unique_ptr<BTNode> root);

    NodeStatus Update();

private:
    std::unique_ptr<BTNode> root_;
};