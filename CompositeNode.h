#pragma once

#include "BTNode.h"
#include <vector>
#include <memory>
#include <utility>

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