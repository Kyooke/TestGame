#pragma once

#include "CompositeNode.h"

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
