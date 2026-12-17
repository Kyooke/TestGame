#include "AStar.h"
#include "Floor.h"
#include "Wall.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstddef>
#include <limits>
#include <queue>
#include <vector>

namespace
{
    // 1マス移動する際のコスト
    constexpr int MOVE_COST = 1;

    // 上下左右の4方向を探索する
    constexpr int DIRECTION_COUNT = 4;

    constexpr int DIRECTION_X[DIRECTION_COUNT] =
    {
        0, 0, -1, 1
    };

    constexpr int DIRECTION_Z[DIRECTION_COUNT] =
    {
        1, -1, 0, 0
    };

    // 未探索ノードの初期コスト
    constexpr int INF_COST =
        (std::numeric_limits<int>::max)();

    // 親ノードが存在しないことを表す値
    constexpr std::size_t NO_PARENT =
        (std::numeric_limits<std::size_t>::max)();

    // 経路探索中のみ使用するノード情報
    struct SearchNode
    {
        int gCost = INF_COST;

        // ポインタではなく配列番号で親ノードを管理する
        std::size_t parentIndex = NO_PARENT;

        // 探索が完了しているか
        bool isClosed = false;
    };

    // 優先度付きキューに登録する情報
    struct OpenEntry
    {
        std::size_t index;
        int gCost;
        int fCost;
    };

    // Fコストが小さいノードを優先する
    struct OpenEntryCompare
    {
        bool operator()(
            const OpenEntry& a,
            const OpenEntry& b) const
        {
            if (a.fCost != b.fCost)
            {
                return a.fCost > b.fCost;
            }

            // Fコストが同じ場合は、
            // ゴールに近いと推定されるノードを優先する
            if (a.gCost != b.gCost)
            {
                return a.gCost < b.gCost;
            }

            // 同じコストの場合も探索順序を一定にする
            return a.index > b.index;
        }
    };

    // マンハッタン距離を計算する
    // 上下左右のみ移動できるマップの推定コストに使用する
    int CalculateHeuristic(
        int x,
        int z,
        int goalX,
        int goalZ)
    {
        return
            (std::abs(goalX - x) +
                std::abs(goalZ - z)) * MOVE_COST;
    }

    // マップ座標を1次元配列の番号に変換する
    std::size_t GetNodeIndex(
        int x,
        int z,
        int width)
    {
        return
            static_cast<std::size_t>(z) *
            static_cast<std::size_t>(width) +
            static_cast<std::size_t>(x);
    }

    // マップ範囲内の座標か確認する
    bool IsInsideMap(
        int x,
        int z,
        int width,
        int height)
    {
        return
            x >= 0 &&
            x < width &&
            z >= 0 &&
            z < height;
    }

    // 指定したマスを移動できるか判定する
    bool CanMove(
        Floor* floor,
        Wall* wall,
        int x,
        int z,
        int width,
        int height)
    {
        // 配列の範囲外へのアクセスを防ぐ
        if (!IsInsideMap(x, z, width, height))
        {
            return false;
        }

        const float worldX = static_cast<float>(x);
        const float worldZ = static_cast<float>(z);

        // 床が存在し、壁が存在しないマスのみ移動できる
        return
            floor->IsFloorAt(worldX, worldZ) &&
            !wall->IsWallAt(worldX, worldZ);
    }

    // ゴールから親ノードをたどり、経路を復元する
    std::vector<Node> ReconstructPath(
        const std::vector<SearchNode>& nodes,
        std::size_t goalIndex,
        int width,
        int goalX,
        int goalZ)
    {
        std::vector<Node> path;

        std::size_t currentIndex = goalIndex;

        while (currentIndex != NO_PARENT)
        {
            const SearchNode& searchNode =
                nodes[currentIndex];

            // 配列番号をマップ座標に戻す
            const int x = static_cast<int>(
                currentIndex %
                static_cast<std::size_t>(width)
                );

            const int z = static_cast<int>(
                currentIndex /
                static_cast<std::size_t>(width)
                );

            Node node;

            node.x = x;
            node.z = z;
            node.gCost = searchNode.gCost;

            node.hCost = CalculateHeuristic(
                x,
                z,
                goalX,
                goalZ
            );

            path.push_back(node);

            currentIndex = searchNode.parentIndex;
        }

        // ゴールからスタートの順に取得しているため、
        // 反転してスタートからゴールの順にする
        std::reverse(path.begin(), path.end());

        return path;
    }
}

std::vector<Node> AStar::FindPath(
    Floor* floor,
    Wall* wall,
    int startX,
    int startZ,
    int goalX,
    int goalZ)
{
    if (floor == nullptr || wall == nullptr)
    {
        return {};
    }

    const int width = floor->GetMapWidth();
    const int height = floor->GetMapHeight();

    if (width <= 0 || height <= 0)
    {
        return {};
    }

    // スタートとゴールが移動可能か確認する
    if (!CanMove(
        floor,
        wall,
        startX,
        startZ,
        width,
        height) ||
        !CanMove(
            floor,
            wall,
            goalX,
            goalZ,
            width,
            height))
    {
        return {};
    }

    const std::size_t nodeCount =
        static_cast<std::size_t>(width) *
        static_cast<std::size_t>(height);

    // マップ上の全マスに対応する探索情報を確保する
    // 座標から直接参照することで線形探索を省略する
    std::vector<SearchNode> nodes(nodeCount);

    // Fコストが最小のノードを効率的に取得する
    std::priority_queue<
        OpenEntry,
        std::vector<OpenEntry>,
        OpenEntryCompare
    > openList;

    const std::size_t startIndex =
        GetNodeIndex(startX, startZ, width);

    const std::size_t goalIndex =
        GetNodeIndex(goalX, goalZ, width);

    // スタートノードを初期化する
    nodes[startIndex].gCost = 0;

    openList.push(
        {
            startIndex,
            0,
            CalculateHeuristic(
                startX,
                startZ,
                goalX,
                goalZ
            )
        });

    // 探索するノードがなくなるまで繰り返す
    while (!openList.empty())
    {
        // Fコストが最小のノードを取得する
        const OpenEntry entry = openList.top();

        openList.pop();

        SearchNode& current = nodes[entry.index];

        // 探索済みのノードは処理しない
        if (current.isClosed)
        {
            continue;
        }

        // より短い経路が見つかった場合、
        // 同じ座標が複数回キューに登録されることがある。
        // 古いコストの情報を無視して重複探索を防ぐ。
        if (entry.gCost != current.gCost)
        {
            continue;
        }

        current.isClosed = true;

        // ゴールに到着した場合は経路を復元する
        if (entry.index == goalIndex)
        {
            return ReconstructPath(
                nodes,
                goalIndex,
                width,
                goalX,
                goalZ
            );
        }

        // 配列番号を現在のマップ座標に変換する
        const int currentX = static_cast<int>(
            entry.index %
            static_cast<std::size_t>(width)
            );

        const int currentZ = static_cast<int>(
            entry.index /
            static_cast<std::size_t>(width)
            );

        // 隣接する4方向を探索する
        for (int i = 0; i < DIRECTION_COUNT; i++)
        {
            const int nextX =
                currentX + DIRECTION_X[i];

            const int nextZ =
                currentZ + DIRECTION_Z[i];

            if (!CanMove(
                floor,
                wall,
                nextX,
                nextZ,
                width,
                height))
            {
                continue;
            }

            const std::size_t nextIndex =
                GetNodeIndex(nextX, nextZ, width);

            SearchNode& next = nodes[nextIndex];

            // 探索済みか配列から直接確認する
            if (next.isClosed)
            {
                continue;
            }

            const int newGCost =
                current.gCost + MOVE_COST;

            // 現在より短い経路が見つかった場合のみ更新する
            if (newGCost >= next.gCost)
            {
                continue;
            }

            next.gCost = newGCost;
            next.parentIndex = entry.index;

            const int hCost = CalculateHeuristic(
                nextX,
                nextZ,
                goalX,
                goalZ
            );

            // 更新したコストでキューに登録する
            openList.push(
                {
                    nextIndex,
                    newGCost,
                    newGCost + hCost
                });
        }
    }

    // ゴールまで到達できなかった場合
    return {};
}

float AStar::GetPathLength(
    const std::vector<Node>& path) const
{
    // ノードが1個以下の場合は移動距離が存在しない
    if (path.size() < 2)
    {
        return 0.0f;
    }

    float pathLength = 0.0f;

    // 隣接するノード間の距離を合計する
    for (std::size_t i = 1; i < path.size(); i++)
    {
        const float dx = static_cast<float>(
            path[i].x - path[i - 1].x
            );

        const float dz = static_cast<float>(
            path[i].z - path[i - 1].z
            );

        pathLength += std::sqrt(
            dx * dx + dz * dz
        );
    }

    return pathLength;
}