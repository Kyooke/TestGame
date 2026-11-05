#include "PlayScene.h"

#include "Floor.h"
#include "Player.h"
#include "Enemy.h"

PlayScene::PlayScene(GameObject* parent)
    : GameObject(parent, "PlayScene"),
    pFloor_(nullptr),
    pPlayer_(nullptr)
{
}

void PlayScene::Initialize()
{
    // Floorを先に生成
    pFloor_ = Instantiate<Floor>(this);

    // Playerを生成
    pPlayer_ = Instantiate<Player>(this);

    // Playerに床の情報を渡す
    if (pPlayer_ != nullptr)
    {
        pPlayer_->SetFloor(pFloor_);
    }
    // Enemyを生成
    pEnemy_ = Instantiate<Enemy>(this);

    // Enemyに床の情報を渡す
    if (pEnemy_ != nullptr)
    {
        pEnemy_->SetFloor(pFloor_);
        pEnemy_->SetPlayer(pPlayer_);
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