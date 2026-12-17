#include "PlayScene.h"

#include "Floor.h"
#include "Player.h"
#include "Wall.h"
#include "Enemy.h"
#include "Ally.h"

PlayScene::PlayScene(GameObject* parent)
	: pFloor_(nullptr), pPlayer_(nullptr), pEnemy_(nullptr), pWall_(nullptr), pAlly_(nullptr)
{
}

void PlayScene::Initialize()
{
    pFloor_ = Instantiate<Floor>(this);
    pPlayer_ = Instantiate<Player>(this);
    pEnemy_ = Instantiate<Enemy>(this);
    pWall_ = Instantiate<Wall>(this);
    pAlly_ = Instantiate<Ally>(this);
    if (pFloor_ != nullptr && pPlayer_ != nullptr)
    {
        pPlayer_->SetFloor(pFloor_);
        
    }
    if (pFloor_ != nullptr && pEnemy_ != nullptr)
    {
        pEnemy_->SetFloor(pFloor_);
    }
    if (pWall_ != nullptr && pPlayer_ != nullptr)
    {
        pPlayer_->SetWall(pWall_);

    }
    if (pWall_ != nullptr && pEnemy_ != nullptr)
    {
        pEnemy_->SetWall(pWall_);
    }

    if (pPlayer_ != nullptr && pEnemy_ != nullptr)
    {
        pEnemy_->AddTarget(pPlayer_);
    }

    if (pAlly_ != nullptr && pEnemy_ != nullptr)
    {
        pEnemy_->AddTarget(pAlly_);
    }
    // AllyにFloorを設定
    if (pFloor_ != nullptr && pAlly_ != nullptr)
    {
        pAlly_->SetFloor(pFloor_);
    }

    // AllyにWallを設定
    if (pWall_ != nullptr && pAlly_ != nullptr)
    {
        pAlly_->SetWall(pWall_);
    }

    // AllyにEnemyを設定
    if (pAlly_ != nullptr && pEnemy_ != nullptr)
    {
        pAlly_->SetEnemy(pEnemy_);
    }
	// PlayerにEnemyを設定
    if (pPlayer_ != nullptr && pEnemy_ != nullptr)
    {
		pPlayer_->SetEnemy(pEnemy_);
    }

}

void PlayScene::Update()
{
}

void PlayScene::Draw()
{
}

void PlayScene::Release()
{
}