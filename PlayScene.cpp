#include "PlayScene.h"
#include "Floor.h"
#include "Wall.h"
#include "Player.h"
#include "EscapePlayer.h"
#include "HunterPlayer.h"
#include "Enemy.h"
#include "Ally.h"
#include"TitleScene.h"
#include "Engine/SceneManager.h"

#include <algorithm>
#include <random>
#include <cmath>
#include <utility>
#include <vector>
#include <limits>

PlayScene::PlayScene(GameObject* parent)
    : GameObject(parent, "PlayScene")
{
}

void PlayScene::Initialize()
{
    pFloor_ = Instantiate<Floor>(this);
    pWall_ = Instantiate<Wall>(this);

    pEscapePlayer_ = Instantiate<EscapePlayer>(this);
    pHunterPlayer_ = Instantiate<HunterPlayer>(this);
    pEnemy_ = Instantiate<Enemy>(this);

    pPlayer_ = pEscapePlayer_;

    pEscapePlayer_->Enter();
    pEscapePlayer_->Visible();

    pHunterPlayer_->Leave();
    pHunterPlayer_->Invisible();

    pEscapePlayer_->SetFloor(pFloor_);
    pEscapePlayer_->SetWall(pWall_);
    pEscapePlayer_->SetEnemy(pEnemy_);

    pHunterPlayer_->SetFloor(pFloor_);
    pHunterPlayer_->SetWall(pWall_);

    pEnemy_->SetFloor(pFloor_);
    pEnemy_->SetWall(pWall_);
    pEnemy_->AddTarget(pEscapePlayer_);

    // 出現可能なマスを集める
    std::vector<std::pair<int, int>> spawnPositions;

    const XMFLOAT3 playerPos = pEscapePlayer_->GetPosition();
    const XMFLOAT3 enemyPos = pEnemy_->GetPosition();

    for (int z = 0; z < pFloor_->GetMapHeight(); ++z)
    {
        for (int x = 0; x < pFloor_->GetMapWidth(); ++x)
        {
            const float fx = static_cast<float>(x);
            const float fz = static_cast<float>(z);
            constexpr float radius = 0.15f;

            // 床があるか
            if (!pFloor_->IsFloorAt(fx, fz))
            {
                continue;
            }

            // 壁が近くにないか
            if (pWall_->IsWallAt(fx - radius, fz - radius) ||
                pWall_->IsWallAt(fx + radius, fz - radius) ||
                pWall_->IsWallAt(fx - radius, fz + radius) ||
                pWall_->IsWallAt(fx + radius, fz + radius) ||
                pWall_->IsWallAt(fx, fz))
            {
                continue;
            }

            // プレイヤー・鬼の出現マスを除外
            if ((x == std::round(playerPos.x) &&
                z == std::round(playerPos.z)) ||
                (x == std::round(enemyPos.x) &&
                    z == std::round(enemyPos.z)))
            {
                continue;
            }

            spawnPositions.emplace_back(x, z);
        }
    }

    // 出現候補をランダムに並べ替える
    std::mt19937 randomEngine(std::random_device{}());
    std::shuffle(
        spawnPositions.begin(),
        spawnPositions.end(),
        randomEngine);

    // 候補数を超えて生成しない
    std::size_t count;
    TitleScene* titleScene = dynamic_cast<TitleScene*>(GetRootJob()->FindChildObject("TitleScene"));

	//プレイヤーが鬼の場合は、最大数の10体仲間を生成する
	if (titleScene != nullptr)
    {
        if (titleScene->IsHanter())
        {
            count = (std::min)(
                static_cast<std::size_t>(ALLY_MAX),
                spawnPositions.size());
        }
        //プレイヤーが逃走者の場合は、9体の仲間を生成する
        else
        {
            count = (std::min)(
                static_cast<std::size_t>(ALLY_MAX - 1),
                spawnPositions.size());
        }
    }
    else
    {
        count = (std::min)(
            static_cast<std::size_t>(ALLY_MAX - 1),
            spawnPositions.size());
    }

    for (std::size_t i = 0; i < count; ++i)
    {
        Ally* ally = Instantiate<Ally>(this);

        ally->SetFloor(pFloor_);
        ally->SetWall(pWall_);
        ally->SetEnemy(pEnemy_);

        const auto& [x, z] = spawnPositions[i];

        ally->SetPosition(
            static_cast<float>(x),
            1.0f,
            static_cast<float>(z));

        allies_.push_back(ally);
        pEnemy_->AddTarget(ally);
    }

    for (Ally* ally : allies_)
    {
        ally->SetHuntTargets(allies_, pEscapePlayer_);
    }

    pHunterPlayer_->SetAllies(allies_);
}

void PlayScene::Update()
{
    if (pPlayer_ == pEscapePlayer_ &&
        pEscapePlayer_ != nullptr &&
        pHunterPlayer_ != nullptr &&
        pEscapePlayer_->IsOni())
    {
        pHunterPlayer_->SetPosition(
            pEscapePlayer_->GetPosition());

        pHunterPlayer_->SetRotate(
            pEscapePlayer_->GetRotate());

        pEscapePlayer_->Leave();
        pEscapePlayer_->Invisible();

        pHunterPlayer_->Enter();
        pHunterPlayer_->Visible();

        pPlayer_ = pHunterPlayer_;
    }

    UpdateAllyEnemies();
}

void PlayScene::Draw()
{
}

void PlayScene::Release()
{
}

void PlayScene::UpdateAllyEnemies()
{
    std::vector<GameObject*> enemies;

    if (pEnemy_ != nullptr)
    {
        enemies.push_back(pEnemy_);
    }

    if (pPlayer_ == pHunterPlayer_ &&
        pHunterPlayer_ != nullptr)
    {
        enemies.push_back(pHunterPlayer_);
    }

    for (Ally* ally : allies_)
    {
        if (ally != nullptr && ally->IsOni())
        {
            enemies.push_back(ally);
        }
    }

    for (Ally* ally : allies_)
    {
        if (ally != nullptr && !ally->IsOni())
        {
            ally->SetEnemies(enemies);
        }
    }
}