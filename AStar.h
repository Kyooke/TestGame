
#pragma once

#include <vector>

class Floor;
class Wall;

struct Node
{
    int x;
    int z;

    int gCost;
    int hCost;

    Node* parent;

    int GetFCost() const
    {
        return gCost + hCost;
    }
};

class AStar
{
public:
    std::vector<Node> FindPath(
        Floor* floor,
        Wall* wall,
        int startX,
        int startZ,
        int goalX,
        int goalZ
    );
};
