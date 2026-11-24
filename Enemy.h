
#pragma once

#include "Cpu.h"
#include "Engine/Model.h"
#include "BehaviorTree.h"
#include "AStar.h"

#include <memory>
#include <vector>
#include <unordered_map>
#include <utility>

class Enemy : public Cpu
{
public:
    Enemy(GameObject* parent);

    void Initialize() override;
    void Update() override;
    void Draw() override;
    void Release() override;

    void SetFloor(Floor* floor);

    // 追跡対象を追加
    void AddTarget(GameObject* target)
    {
        if (target != nullptr)
        {
            targets_.push_back(target);
        }
    }

private:

    // ==============================
    // 追跡対象・移動情報
    // ==============================

    // 逃走者の追跡対象
    std::vector<GameObject*> targets_;

    // 追跡対象ごとの移動情報
    struct TargetInfo
    {
        XMFLOAT3 previousPosition = { 0.0f, 0.0f, 0.0f };
        XMFLOAT3 velocity = { 0.0f, 0.0f, 0.0f };
        bool initialized = false;
    };

    std::unordered_map<GameObject*, TargetInfo> targetInfos_;

    GameObject* pTarget_;

    // 追跡対象の移動情報を更新
    void UpdateTargetInfo();

    // 追跡対象の予測位置を取得
    XMFLOAT3 GetPredictedTargetPosition();


    // ==============================
    // ビヘイビアツリー
    // ==============================

    std::unique_ptr<BehaviorTree> behaviorTree_;

    bool CanSeePlayer();

    NodeStatus ChasePlayer();
    NodeStatus Patrol();


    // ==============================
    // 視界判定
    // ==============================

    bool CheckSight();

    bool IsInViewDistance(float distance);
    bool IsInViewAngle(float dx, float dz);
    bool IsBlockedByWall(float dx, float dz, float distance);


    // ==============================
    // 追跡処理
    // ==============================

    void ResetChase();

    // 追跡経路を更新
    void UpdateChasePath(const XMFLOAT3& targetPos);

    // 直線移動できるか確認
    bool CanMoveStraight(float targetX, float targetZ);

    // 経路に沿って移動
    void MoveAlongPath();


    // ==============================
    // 巡回処理
    // ==============================

    bool SelectPatrolGoal();

    // 巡回履歴を更新
    void UpdatePatrolHistory();

    // 巡回経路をリセット
    void ResetPatrolPath();

    // 巡回経路に沿って移動
    void MoveAlongPatrolPath(float targetAngle);

    // 巡回目的地の候補を取得
    std::vector<std::pair<int, int>> GetPatrolCandidates(
        int currentX,
        int currentZ
    );

    // 候補から巡回目的地を決定
    bool TrySetPatrolGoal(
        const std::vector<std::pair<int, int>>& candidates,
        int currentX,
        int currentZ
    );


    // ==============================
    // メンバー変数
    // ==============================

    int hEnemy_;

    AStar astar_;
    std::vector<Node> path_;

    bool wasChasing_;

    // マスごとの最終訪問フレーム
    std::vector<std::vector<int>> lastVisitedFrame_;

    // ゲーム開始からの経過フレーム
    int currentFrame_;

    // 次の巡回目的地
    int patrolGoalX_;
    int patrolGoalZ_;

    int pathIndex_;
    int lostTimer_;
};
