#pragma once

#include <vector>

class Floor;
class Wall;

// 経路探索の結果として返すノード
struct Node
{
    // マップ上の座標
    int x = 0;
    int z = 0;

    // スタートからの移動コスト
    int gCost = 0;

    // ゴールまでの推定コスト
    int hCost = 0;

    // ノードの総評価コスト
    int GetFCost() const
    {
        return gCost + hCost;
    }
};

class AStar
{
public:
    // スタートからゴールまでの最短経路を探索する
    // 経路が存在しない場合は空の配列を返す
    std::vector<Node> FindPath(
        Floor* floor,
        Wall* wall,
        int startX,
        int startZ,
        int goalX,
        int goalZ
    );

    // 経路全体の移動距離を取得する
    float GetPathLength(const std::vector<Node>& path) const;
};