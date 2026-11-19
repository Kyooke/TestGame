#include "AStar.h"
#include "Floor.h"
#include "Wall.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>

std::vector<Node> AStar::FindPath(
    Floor* floor,
    Wall* wall,
    int startX,
    int startZ,
    int goalX,
    int goalZ)
{
    std::vector<Node> path;

    if (floor == nullptr || wall == nullptr)
    {
        return path;
    }

    // 移動可能か判定
    auto CanMove = [&](int x, int z)
        {
            return floor->IsFloorAt(
                static_cast<float>(x),
                static_cast<float>(z))
                && !wall->IsWallAt(
                    static_cast<float>(x),
                    static_cast<float>(z));
        };

    // スタートとゴールの確認
    if (!CanMove(startX, startZ) ||
        !CanMove(goalX, goalZ))
    {
        return path;
    }

    // ノードを管理する
    std::vector<std::unique_ptr<Node>> nodes;
    std::vector<Node*> openList;
    std::vector<Node*> closedList;

    auto CreateNode = [&](int x, int z, int gCost,
        int hCost, Node* parent)
        {
            auto node = std::make_unique<Node>();

            node->x = x;
            node->z = z;
            node->gCost = gCost;
            node->hCost = hCost;
            node->parent = parent;

            Node* result = node.get();
            nodes.push_back(std::move(node));

            return result;
        };

    // マンハッタン距離
    auto Heuristic = [&](int x, int z)
        {
            return abs(goalX - x) + abs(goalZ - z);
        };

    // スタートノード
    openList.push_back(
        CreateNode(startX, startZ, 0,
            Heuristic(startX, startZ), nullptr)
    );

    // 上下左右
    const int dx[] = { 0, 0, -1, 1 };
    const int dz[] = { 1, -1, 0, 0 };

    while (!openList.empty())
    {
        // Fコストが最小のノードを探す
        auto it = std::min_element(
            openList.begin(),
            openList.end(),
            [](Node* a, Node* b)
            {
                return a->GetFCost() < b->GetFCost();
            });

        Node* current = *it;

        openList.erase(it);
        closedList.push_back(current);

        // ゴールに到着
        if (current->x == goalX &&
            current->z == goalZ)
        {
            Node* node = current;

            while (node != nullptr)
            {
                path.push_back(*node);
                node = node->parent;
            }

            std::reverse(path.begin(), path.end());

            return path;
        }

        // 隣接する4方向を調べる
        for (int i = 0; i < 4; i++)
        {
            int nextX = current->x + dx[i];
            int nextZ = current->z + dz[i];

            if (!CanMove(nextX, nextZ))
            {
                continue;
            }

            // 調査済みか確認
            bool closed = false;

            for (Node* node : closedList)
            {
                if (node->x == nextX &&
                    node->z == nextZ)
                {
                    closed = true;
                    break;
                }
            }

            if (closed)
            {
                continue;
            }

            int newGCost = current->gCost + 1;

            Node* existing = nullptr;

            for (Node* node : openList)
            {
                if (node->x == nextX &&
                    node->z == nextZ)
                {
                    existing = node;
                    break;
                }
            }

            if (existing != nullptr)
            {
                if (newGCost < existing->gCost)
                {
                    existing->gCost = newGCost;
                    existing->parent = current;
                }
            }
            else
            {
                openList.push_back(
                    CreateNode(
                        nextX,
                        nextZ,
                        newGCost,
                        Heuristic(nextX, nextZ),
                        current
                    )
                );
            }
        }
    }

    // 経路が見つからなかった
    return path;
}
