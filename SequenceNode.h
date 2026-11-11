#pragma once

#include "CompositeNode.h"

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
