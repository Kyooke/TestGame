#pragma once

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